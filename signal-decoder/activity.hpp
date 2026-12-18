#pragma once
#include "decode.hpp"
#include <filesystem>
#include <sqlite3.h>
#include <tuple>
namespace signaldecoder {
inline string route(double f) {
  for (auto entry :
       {make_pair(442100000, "KT9Y"), make_pair(442200000, "W9NJM"),
        make_pair(442500000, "WX9PIA")})
    for (int step : {0, 5000000}) {
      double delta = f - entry.first - step;
      if (abs(delta) <= 3000) {
        char t[96];
        snprintf(t, sizeof t, "%s %s  (%+.1f kHz)", entry.second,
                 step ? "input" : "output", delta / 1000);
        return t;
      }
    }
  return {};
}
struct Activity {
  sqlite3 *dir = nullptr, *db = nullptr;
  string latest, warning;
  bool record = true, dirty = true;
  vector<string> results;
  using Key = tuple<int, int, bool, bool, int>;
  map<Key, Hit> open, last;
  static string ident(int n) { return n < 0 ? "?" : to_string(n); }
  Activity(const string &folder) {
    if (sqlite3_open_v2((folder + "/dmr-directory.sqlite").c_str(), &dir,
                        SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK)
      warning = "Directory unavailable";
    if (sqlite3_open((folder + "/dmr-history.sqlite").c_str(), &db) !=
            SQLITE_OK ||
        sqlite3_exec(db,
                     "CREATE TABLE IF NOT EXISTS events(id INTEGER PRIMARY "
                     "KEY, line TEXT NOT NULL);CREATE TABLE IF NOT EXISTS "
                     "settings(record INTEGER);",
                     nullptr, nullptr, nullptr) != SQLITE_OK) {
      warning = "Log unavailable";
      record = false;
      return;
    }
    sqlite3_stmt *s = nullptr;
    if (sqlite3_prepare_v2(db, "SELECT record FROM settings LIMIT 1", -1, &s,
                           nullptr) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW)
      record = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);
  }
  ~Activity() {
    sqlite3_close(dir);
    sqlite3_close(db);
  }
  string label(int id, bool tg) {
    sqlite3_stmt *s = nullptr;
    string out = to_string(id);
    if (sqlite3_prepare_v2(dir,
                           tg ? "SELECT name FROM groupset WHERE id=?"
                              : "SELECT name FROM radios WHERE id=?",
                           -1, &s, nullptr) == SQLITE_OK) {
      sqlite3_bind_int(s, 1, id);
      if (sqlite3_step(s) == SQLITE_ROW)
        out += "  " + string((const char *)sqlite3_column_text(s, 0));
    }
    sqlite3_finalize(s);
    return out;
  }
  void reset() {
    open.clear();
    last.clear();
    latest.clear();
  }
  void accept(Hit h, double hz) {
    Key key{h.src, h.dst, h.priv, h.base, h.slot};
    if (last.count(key) && last[key].end == h.end &&
        h.sample - last[key].sample < 12000)
      return;
    if (last.size() > 1024)
      last.clear();
    last[key] = h;
    for (auto i = open.begin(); i != open.end();) {
      if (h.sample - i->second.sample > 24000LL * 600)
        i = open.erase(i);
      else
        ++i;
    }
    string duration;
    if (!h.end) {
      for (auto i = open.begin(); i != open.end();) {
        if (i->second.slot == h.slot && i->second.base == h.base)
          i = open.erase(i);
        else
          ++i;
      }
      open[key] = h;
    } else if (open.count(key)) {
      auto start = open[key];
      open.erase(key);
      if ((start.cc < 0 || h.cc < 0 || h.cc == start.cc) &&
          h.sample > start.sample) {
        char tmp[40];
        snprintf(tmp, sizeof tmp, "  %.2f s",
                 (h.sample - start.sample) / 24000.);
        duration = tmp;
      }
    }
    char stamp[48], freq[48];
    tm loc;
    localtime_r(&h.stamp, &loc);
    strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", &loc);
    snprintf(freq, sizeof freq, "%.6f MHz", hz / 1e6);
    latest = string(stamp) + (h.end ? "  END" : "  START") + duration + "\n" +
             (h.priv ? "Private " : "TG ") + label(h.dst, !h.priv) +
             "\nRadio " + label(h.src, false) + "\nCC " + ident(h.cc) +
             "   TS " + (h.slot ? to_string(h.slot) : "?") + "   " + freq;
    auto r = route(hz);
    if (!r.empty())
      latest += "\n" + r;
    if (!record)
      return;
    sqlite3_stmt *s = nullptr;
    if (sqlite3_prepare_v2(db, "INSERT INTO events(line) VALUES(?)", -1, &s,
                           nullptr) == SQLITE_OK) {
      sqlite3_bind_text(s, 1, latest.c_str(), -1, SQLITE_TRANSIENT);
      if (sqlite3_step(s) != SQLITE_DONE)
        warning = "Log write failed";
    } else
      warning = "Log unavailable";
    sqlite3_finalize(s);
    dirty = true;
    sqlite3_exec(
        db, "DELETE FROM events WHERE id <= (SELECT MAX(id) FROM events)-10000",
        nullptr, nullptr, nullptr);
  }
  void search(const char *q) {
    results.clear();
    sqlite3_stmt *s = nullptr;
    if (sqlite3_prepare_v2(
            db,
            "SELECT line FROM events WHERE instr(lower(line),lower(?))>0 ORDER "
            "BY id DESC LIMIT 100",
            -1, &s, nullptr) == SQLITE_OK) {
      sqlite3_bind_text(s, 1, q, -1, SQLITE_TRANSIENT);
      while (sqlite3_step(s) == SQLITE_ROW)
        results.emplace_back((const char *)sqlite3_column_text(s, 0));
    }
    sqlite3_finalize(s);
    dirty = false;
  }
  void toggle() {
    if (sqlite3_exec(
            db,
            record ? "DELETE FROM settings;INSERT INTO settings VALUES(1)"
                   : "DELETE FROM settings;INSERT INTO settings VALUES(0)",
            nullptr, nullptr, nullptr) != SQLITE_OK)
      warning = "Setting not saved";
  }
  void erase() {
    if (sqlite3_exec(db, "DELETE FROM events", nullptr, nullptr, nullptr) !=
        SQLITE_OK)
      warning = "Log erase failed";
    dirty = true;
  }
};
} // namespace signaldecoder
