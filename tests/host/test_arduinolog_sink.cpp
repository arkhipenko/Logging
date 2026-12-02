/**
  ******************************************************************************
  * @file           : test_arduinolog_sink.cpp
  * @brief          : ArduinoLog interface on the host with LOGGING_ARDUINOLOG_SINK:
  *                   no Arduino header on the include path, Log writes to a
  *                   sink function, prefix and suffix receive the sink
  ******************************************************************************
  */

#include <ArduinoLog.h>
#include <stdio.h>
#include <string.h>
#include <string>

#if !LOG_COMPAT_SINK
#error "this test must be built with -DLOGGING_ARDUINOLOG_SINK"
#endif

static int g_failures = 0;
static int g_checks = 0;

static std::string g_out;
static void sink(const char *data, size_t len) { g_out.append(data, len); }
static std::string take() { std::string s = g_out; g_out.clear(); return s; }

static void check(const std::string &got, const std::string &want, const char *what) {
    g_checks++;
    if (got != want) {
        printf("FAIL %s: got \"%s\", want \"%s\"\n", what, got.c_str(), want.c_str());
        g_failures++;
    }
}

static void prefix(log_sink_t out) { out("PFX ", 4); }
static void suffix(log_sink_t out) { out("<SFX>", 5); }

enum class Mode : uint8_t { Idle = 3 };

static_assert(ARDUINO_LOG_LEVEL_WARNING == LOG_LEVEL_WARNING, "prefixed names");

int main() {
    Log.notice("before begin" CR);
    check(take(), "", "nothing is logged before begin()");

    Log.begin(ARDUINO_LOG_LEVEL_VERBOSE, sink);
    Log.setPrefix(prefix);

    // Layout and levels, as with the Print driver
    Log.trace("setupLogging()" CR);
    check(take(), "PFX T: setupLogging()\n", "trace layout with prefix");
    Log.fatal("f" CR);    check(take(), "PFX F: f\n", "fatal");
    Log.error("e" CR);    check(take(), "PFX E: e\n", "error");
    Log.warning("w" CR);  check(take(), "PFX W: w\n", "warning");
    Log.notice("n" CR);   check(take(), "PFX N: n\n", "notice");
    Log.verbose("v" CR);  check(take(), "PFX V: v\n", "verbose");
    Log.notice("no CR");  check(take(), "PFX N: no CR\n", "message without CR is one line");

    // Suffix receives the sink too
    Log.setSuffix(suffix);
    Log.notice("s" CR);   check(take(), "PFX N: s\n<SFX>", "suffix after the line end");
    Log.setSuffix(NULL);

    // Format options
    Log.notice("v=%04x" CR, 26);                 check(take(), "PFX N: v=001a\n", "%04x");
    Log.notice("r=%X" CR, 26);                   check(take(), "PFX N: r=0x1A\n", "bare %X keeps 0x");
    Log.notice("t=%lu ms" CR, 5000UL);           check(take(), "PFX N: t=5000 ms\n", "%lu");
    Log.notice("p=%.1F" CR, 3.14159f);           check(take(), "PFX N: p=3.1\n", "%.1F");
    Log.notice("f=%F" CR, 2.5);                  check(take(), "PFX N: f=2.50\n", "bare %F two decimals");
    Log.notice("k=%-8s|" CR, "ab");              check(take(), "PFX N: k=ab      |\n", "%-8s");
    Log.notice("S=%S" CR, "txt");                check(take(), "PFX N: S=txt\n", "%S with a char pointer");
    Log.notice("b=%t %T" CR, true, false);       check(take(), "PFX N: b=T false\n", "%t %T");
    Log.notice("m=%d" CR, Mode::Idle);           check(take(), "PFX N: m=3\n", "enum class");
    Log.notice("big=%llu" CR, 1234567890123ULL); check(take(), "PFX N: big=1234567890123\n", "%llu");
    const char *np = NULL;
    Log.notice("p=%s" CR, np);                   check(take(), "PFX N: p=(null)\n", "NULL string");
    Log.notice("missing %d %d" CR, 1);           check(take(), "PFX N: missing 1 <?>\n", "missing argument marker");

    // A flash string (F() in a file that also includes Arduino.h) prints as text
    const __FlashStringHelper *fs = reinterpret_cast<const __FlashStringHelper *>("fl");
    Log.notice("F=%S" CR, fs);                   check(take(), "PFX N: F=fl\n", "flash string argument");
    Log.notice(reinterpret_cast<const __FlashStringHelper *>("ff %d" CR), 7);
    check(take(), "PFX N: ff 7\n", "flash string format");

    // Level filter and disable()
    Log.setLevel(ARDUINO_LOG_LEVEL_WARNING);
    Log.notice("hidden" CR);  check(take(), "", "notice filtered at WARNING");
    Log.warning("shown" CR);  check(take(), "PFX W: shown\n", "warning passes at WARNING");
    Log.setLevel(ARDUINO_LOG_LEVEL_VERBOSE);
    Log.disable();
    Log.notice("off" CR);     check(take(), "", "disabled");
    Log.enable();
    Log.notice("on" CR);      check(take(), "PFX N: on\n", "enabled again");

    // setOutput(NULL) drops the output, a new sink takes it back
    Log.setOutput(NULL);
    Log.notice("nowhere" CR); check(take(), "", "no output after setOutput(NULL)");
    Log.setOutput(sink);
    Log.notice("back" CR);    check(take(), "PFX N: back\n", "output restored");

    log_deinit();
    printf("%s: %d checks, %d failures\n", g_failures ? "FAILED" : "OK", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
