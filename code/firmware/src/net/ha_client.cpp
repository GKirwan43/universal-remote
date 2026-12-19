#include "net/ha_client.h"
#include "store/settings_store.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <atomic>

static constexpr uint16_t CONNECT_MS = 5000;
// HA answers a service call only once it's done, which takes a while for cloud lights (Govee).
static constexpr uint16_t REPLY_MS = 10000;

// A Stream that swallows whatever is written to it.
struct Discard : Stream
{
  size_t write(uint8_t) override { return 1; }
  size_t write(const uint8_t *, size_t n) override { return n; }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
};

// One request. Returns the HTTP status (< 0 = couldn't connect); `error` is set for anything but 200.
// `response` = nullptr reads and discards the body: a service call replies with the full state
// of everything it changed, tens of KB for lights with long effect lists, too much to hold in RAM.
static int request(const String &url, const String &token, const char *method, const String &path,
                   const String &body, String *response, String &error)
{
  // Clients before http: locals are destroyed in reverse, and ~HTTPClient calls stop() on its
  // client, so the clients must still exist then (else it closes some other live socket).
  NetworkClient plain;
  NetworkClientSecure tls;
  HTTPClient http;
  tls.setInsecure();   // home servers usually have self-signed or LAN-only certificates
  http.setTimeout(REPLY_MS);
  http.setConnectTimeout(CONNECT_MS);

  const String endpoint = url + path;
  const bool ok = url.startsWith("https://") ? http.begin(tls, endpoint) : http.begin(plain, endpoint);
  if (!ok)
  {
    error = "That address isn't valid.";
    return -1;
  }
  http.addHeader("Authorization", "Bearer " + token);
  if (body.length())
    http.addHeader("Content-Type", "application/json");
  const int code = http.sendRequest(method, body);

  if (code == 200)
  {
    if (response)
      *response = http.getString();
    else
    {
      Discard sink;
      http.writeToStream(&sink);   // read it all, a buffer at a time, so the connection ends cleanly
    }
  }
  else if (code == 401)
    error = "Home Assistant didn't accept the access token.";
  else if (code >= 300 && code < 400)
    error = "That address redirects somewhere else. Try https:// or the address it redirects to.";
  else if (code < 0)
  {
    error = "Couldn't reach Home Assistant at that address.";
    // DNS, refused, TLS handshake, timeout...: only the library knows which.
    Serial.printf("HA %s %s: %s\n", method, endpoint.c_str(), HTTPClient::errorToString(code).c_str());
  }
  else
    error = "Home Assistant replied with error " + String(code) + ".";
  http.end();
  return code;
}

bool haTest(const String &url, const String &token, String &version, String &error)
{
  // /api/config needs a valid token and includes the version.
  String body;
  if (request(url, token, "GET", "/api/config", "", &body, error) != 200)
    return false;
  const int i = body.indexOf("\"version\":\"");
  version = i < 0 ? String() : body.substring(i + 11, body.indexOf('"', i + 11));
  return true;
}

// ============================ Background jobs ============================

bool haConfigured()
{
  String url, token;
  return storeGetHa(url, token);
}

static std::atomic<HaJob> state{HaJob::Idle};
static String jobUrl, jobToken, jobIds;             // set before the worker starts; jobIds empty = load groups
static std::vector<HaGroup> groups;                 // written only while Busy
static String jobError;

// Every group helper in HA, by name, one "entity_id <tab> name" line each (no JSON parser needed).
static const char *GROUPS_TEMPLATE =
    "{\"template\":\"{% for s in states | selectattr('entity_id', 'in', integration_entities('group'))"
    " | sort(attribute='name') %}{{ s.entity_id }}\\t{{ s.name }}\\n{% endfor %}\"}";   // \\t, \\n: JSON escapes

static void parseGroups(const String &text)
{
  groups.clear();
  int start = 0;
  while (start < (int)text.length())
  {
    int end = text.indexOf('\n', start);
    if (end < 0)
      end = text.length();
    const String line = text.substring(start, end);
    start = end + 1;
    const int tab = line.indexOf('\t');
    if (tab > 0)
      groups.push_back({line.substring(0, tab), line.substring(tab + 1)});
  }
}

// Asks HA whether any of the entities is on, then turns them all off if so, else all on.
static int toggle(String &error)
{
  String ids = jobIds, response;
  ids.replace(",", "', '");
  // A group is "on" when any member is.
  const String check = "{\"template\":\"{{ ['" + ids + "'] | select('is_state', 'on') | list | count > 0 }}\"}";
  int code = request(jobUrl, jobToken, "POST", "/api/template", check, &response, error);
  if (code != 200)
    return code;
  const char *service = response.startsWith("True") ? "turn_off" : "turn_on";
  String list = jobIds;
  list.replace(",", "\",\"");
  return request(jobUrl, jobToken, "POST", String("/api/services/homeassistant/") + service,
                 "{\"entity_id\":[\"" + list + "\"]}", nullptr, error);
}

static void run()
{
  String response, error;
  int code;
  if (jobIds.isEmpty())
  {
    code = request(jobUrl, jobToken, "POST", "/api/template", GROUPS_TEMPLATE, &response, error);
    if (code == 200)
      parseGroups(response);
  }
  else
    code = toggle(error);

  if (code == 200)
    state = HaJob::Done;
  else
  {
    jobError = error;
    Serial.printf("HA %s failed: %s\n", jobIds.isEmpty() ? "groups" : jobIds.c_str(), error.c_str());
    state = HaJob::Failed;
  }
}

static void worker(void *)
{
  run();                  // in its own function so its Strings are freed before the task deletes itself
  vTaskDelete(nullptr);
}

static bool start(const String &ids)
{
  if (state == HaJob::Busy)
    return false;
  if (!storeGetHa(jobUrl, jobToken))
  {
    jobError = "Home Assistant not set up. Set it up in the web app.";
    state = HaJob::Failed;
    return true;
  }
  jobIds = ids;
  jobIds.replace(" ", "");
  state = HaJob::Busy;
  // HTTPS needs a deep stack (mbedTLS).
  if (xTaskCreate(worker, "ha", 12288, nullptr, 1, nullptr) != pdPASS)
  {
    jobError = "Out of memory.";
    state = HaJob::Failed;
  }
  return true;
}

bool haGroupsStart() { return start(""); }
bool haToggleStart(const String &entityIds) { return start(entityIds); }

HaJob haJobState() { return state; }
const std::vector<HaGroup> &haGroups() { return groups; }
const String &haJobError() { return jobError; }
