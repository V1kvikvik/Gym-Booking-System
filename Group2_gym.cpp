#include <fstream>
#include <iostream>
#include <print>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

const string DATA_FILE = "sessions.csv";
const string JSON_FILE = "sessions.json";

struct Session {
  string name;
  string day;
  int capacity;
  vector<string> attendees;
};

int read_int(const string &prompt) {
  while (true) {
    print("{}", prompt);
    string data;
    if (!getline(cin, data)) {
      throw runtime_error("input closed");
    }
    try {
      size_t pos{};
      int value{stoi(data, &pos)};
      if (pos == data.size()) {
        return value;
      }
    } catch (const exception &) {
    }
    println("Invalid number, try again.");
  }
}
string read_string(const string &prompt) {
  print("{}", prompt);
  string data;
  if (!getline(cin, data)) {
    throw runtime_error("input closed");
  }
  return data;
}

class Gym {
private:
  vector<Session> sessions_;
  Session &findSessionByName(const string &name) {
    for (auto &session : sessions_) {
      if (session.name == name) {
        return session;
      }
    }
    throw invalid_argument("Session " + name + " not found");
  }
  const Session &findSessionByName(const string &name) const {
    for (const auto &session : sessions_) {
      if (session.name == name) {
        return session;
      }
    }
    throw invalid_argument("Session " + name + " not found");
  }
  bool exists(const string &name) const {
    for (const auto &session : sessions_) {
      if (session.name == name) {
        return true;
      }
    }
    return false;
  }
  bool alreadyAttending(const Session &session, const string &member) const {
    for (const auto &attendee : session.attendees)
      if (attendee == member)
        return true;
    return false;
  }
  static void check_chars(const string &value, const string &what) {
    if (value.find_first_of(",;\"\\") != string::npos)
      throw invalid_argument(what + " cannot contain , ; \" or \\");
  }

public:
  vector<Session> sessions() const { return sessions_; }
  int freePlaces(const string &session_name) const {
    const Session &s = findSessionByName(session_name);
    return s.capacity - static_cast<int>(s.attendees.size());
  }
  vector<Session> bookedBy(const string &member) const {
    vector<Session> res;
    for (const auto &session : sessions_) {
      if (alreadyAttending(session, member)) {
        res.push_back(session);
      }
    }
    return res;
  }
  void addSession(const string &name, const string &day, int capacity) {
    if (name.empty()) {
      throw invalid_argument("Name of a session cannot be empty");
    }
    if (day.empty()) {
      throw invalid_argument("Day input cannot be empty");
    }
    check_chars(name, "Session name");
    check_chars(day, "Day");
    if (capacity <= 0 || capacity > 30) {
      throw invalid_argument("Capacity must be between 1 and 30");
    }
    bool found = exists(name);
    if (found) {
      throw invalid_argument("Session " + name + " already exists");
    }
    sessions_.push_back({name, day, capacity, {}});
  }
  void book(const string &session_name, const string &member) {
    auto &session = findSessionByName(session_name);
    if (member.empty()) {
      throw invalid_argument("The name cannot be empty");
    }
    if (static_cast<int>(session.attendees.size()) >= session.capacity) {
      throw invalid_argument("Session is full");
    }
    if (alreadyAttending(session, member)) {
      throw invalid_argument("The member is already attending");
    }
    session.attendees.push_back(member);
  }
  void cancel(const string &session_name, const string &member) {
    auto &session = findSessionByName(session_name);
    if (!alreadyAttending(session, member)) {
      throw invalid_argument("The member is not attending this session");
    }
    for (size_t i{}; i < session.attendees.size(); ++i) {
      if (session.attendees[i] == member) {
        session.attendees.erase(session.attendees.begin() + i);
        return;
      }
    }
  }
  void load(const string &filename) {
    ifstream file{filename};
    if (!file) {
      println("{} not found", filename);
      return;
    }
    string line{};
    int counter{};
    getline(file, line);
    ++counter;
    while (getline(file, line)) {
      ++counter;
      vector<string> parts;
      while (line.find(',') != string::npos) {
        string part = line.substr(0, line.find(','));
        line = line.substr(line.find(',') + 1);
        parts.push_back(part);
      }
      parts.push_back(line);

      try {
        if (parts.size() > 4 || parts.size() < 3) {
          throw invalid_argument("incorrect amount of parts in a line");
        }
        int capacity{};
        try {
          size_t pos{};
          capacity = stoi(parts[2], &pos);
          if (pos != parts[2].size())
            throw invalid_argument("");
        } catch (const exception &) {
          throw invalid_argument("capacity '" + parts[2] + "' is not a number");
        }
        addSession(parts[0], parts[1], capacity);
        try {
          if (parts.size() == 4 && parts[3] != "") {
            while (parts[3].find(';') != string::npos) {
              string name = parts[3].substr(0, parts[3].find(';'));
              parts[3] = parts[3].substr(parts[3].find(';') + 1);
              book(parts[0], name);
            }
            book(parts[0], parts[3]);
          }
        } catch (const exception &) {
          sessions_.pop_back();
          throw;
        }

      } catch (const exception &e) {
        println("Line {} skipped: {}", counter, e.what());
      }
    }
  }
  void save(const string &filename) const {
    ofstream file{filename};
    if (!file)
      throw runtime_error("Cannot open " + filename + " for writing");

    println(file, "name,day,capacity,members");
    for (const auto &session : sessions_) {
      print(file, "{},{},{},", session.name, session.day, session.capacity);
      for (size_t i = 0; i < session.attendees.size(); ++i) {
        if (i > 0) {
          print(file, ";");
        }
        print(file, "{}", session.attendees[i]);
      }
      println(file);
    }
  }
  void export_to_json(const string &filename) const {
    ofstream file{filename};
    if (!file)
      throw runtime_error("Cannot open " + filename + " for writing");

    println(file, "[");
    for (size_t s = 0; s < sessions_.size(); ++s) {
      const Session &session = sessions_[s];
      println(file, "  {{");
      println(file, "    \"name\": \"{}\",", session.name);
      println(file, "    \"day\": \"{}\",", session.day);
      println(file, "    \"capacity\": {},", session.capacity);
      print(file, "    \"members\": [");
      for (size_t i = 0; i < session.attendees.size(); ++i) {
        if (i > 0)
          print(file, ", ");
        print(file, "\"{}\"", session.attendees[i]);
      }
      println(file, "]");
      println(file, "  }}{}", s + 1 < sessions_.size() ? "," : "");
    }
    println(file, "]");
  }
};

int main() {
  try {
    Gym gym;
    gym.load(DATA_FILE);

    while (true) {
      println("\n1. List sessions\n2. Add session\n3. Book a place\n"
              "4. Cancel a booking\n5. Show the bookings of a member\n"
              "6. Save\n7. Export to JSON\n0. Exit (saves automatically)");
      int option = read_int("Option: ");

      try {
        if (option == 0) {
          gym.save(DATA_FILE);
          println("Saved");
          return 0;
        } else if (option == 1) {
          for (const auto &session : gym.sessions()) {
            println("{} {} {}/{}", session.name, session.day,
                    session.attendees.size(), session.capacity);
          }
        } else if (option == 2) {
          string name = read_string("Session name: ");
          string day = read_string("Day of the week: ");
          int capacity = read_int("Capacity: ");
          gym.addSession(name, day, capacity);
          println("Session added");
        } else if (option == 3) {
          string s = read_string("Session: ");
          string m = read_string("Member: ");
          gym.book(s, m);
          println("Booked");
        } else if (option == 4) {
          string s = read_string("Session: ");
          string m = read_string("Member: ");
          gym.cancel(s, m);
          println("Booking cancelled");
        } else if (option == 5) {
          string m = read_string("Member: ");
          auto booked = gym.bookedBy(m);
          if (booked.empty()) {
            println("No bookings for {}", m);
          }
          for (const auto &session : booked) {
            println("{}", session.name);
          }
        } else if (option == 6) {
          gym.save(DATA_FILE);
          println("Saved");
        } else if (option == 7) {
          gym.export_to_json(JSON_FILE);
          println("Exported");
        } else {
          println("Error: invalid option");
        }
      } catch (const exception &e) {
        println("Error: {}", e.what());
      }
    }
  } catch (const exception &e) {
    println("Fatal error: {}", e.what());
    return 1;
  }
}