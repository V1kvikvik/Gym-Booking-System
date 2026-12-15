#include <fstream>
#include <iostream>
#include <print>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Single place for names of both files to save data
const string DATA_FILE = "sessions.csv";
const string JSON_FILE = "sessions.json";

// A struct to store data about a session in one place
struct Session {
  string name;
  string day;
  int capacity;
  vector<string> attendees;
};

// A toolbox function to safely read an integer
// Asks again if it's not valid
int read_int(const string &prompt) {
  while (true) {
    print("{}", prompt);
    string data;
    if (!getline(cin, data)) {
      throw runtime_error("input closed");
    }
    try {
      // pos shows how many characters stoi read
      // so "12abc" is not accepted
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

// A toolbox function to read a whole line
// Names can contain spaces, so we use getline instead of cin
string read_string(const string &prompt) {
  print("{}", prompt);
  string data;
  if (!getline(cin, data)) {
    throw runtime_error("input closed");
  }
  return data;
}

// The class that stores sessions and their rules
class Gym {
private:
// Private variables and methods that can be only accessible through public methods
  vector<Session> sessions_;
  // Function with the same functionality, but compiler chooses one
  // by the constantness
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
  // Like findSessionByName, but answers yes/no instead of throwing
  bool exists(const string &name) const {
    for (const auto &session : sessions_) {
      if (session.name == name) {
        return true;
      }
    }
    return false;
  }
  // Takes the session itself, so the caller does not search for it twice
  bool alreadyAttending(const Session &session, const string &member) const {
    for (const auto &attendee : session.attendees)
      if (attendee == member)
        return true;
    return false;
  }
  // , and ; are separators in CSV, " and \ break JSON
  // so we don't allow them in names
  static void check_chars(const string &value, const string &what) {
    if (value.find_first_of(",;\"\\") != string::npos)
      throw invalid_argument(what + " cannot contain , ; \" or \\");
  }

public:
  // Returns a copy, so the caller can read the data but never modify
  vector<Session> sessions() const { return sessions_; }
  // Cast to int, because int - size_t would be unsigned
  int freePlaces(const string &session_name) const {
    const Session &s = findSessionByName(session_name);
    return s.capacity - static_cast<int>(s.attendees.size());
  }
  // All sessions in which `member` has a booking
  vector<Session> bookedBy(const string &member) const {
    vector<Session> res;
    for (const auto &session : sessions_) {
      if (alreadyAttending(session, member)) {
        res.push_back(session);
      }
    }
    return res;
  }
  // checking every rule first
  // throwing invalid_argument if broken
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
    // only now we change the data, all rules passed
    sessions_.push_back({name, day, capacity, {}});
  }
  // Same idea: check all rules, then add the member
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
  // A member appears at most once(because of the rules inside book)
  // so we stop right after erasing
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
  // Loads the session from CSV, first header then sessions
  // Every line goes through addSession and book, so the file
  // obeys the same rules as the keyboard
  void load(const string &filename) {
    ifstream file{filename};
    // No file is not an error, we just start empty
    if (!file) {
      println("{} not found", filename);
      return;
    }
    string line{};
    // Line number for the "Line N skipped" message
    int counter{};
    // Skip the header
    getline(file, line);
    ++counter;
    while (getline(file, line)) {
      ++counter;
      // Split the line by ','
      // The last part is what is left after the last ','
      vector<string> parts;
      while (line.find(',') != string::npos) {
        string part = line.substr(0, line.find(','));
        line = line.substr(line.find(',') + 1);
        parts.push_back(part);
      }
      parts.push_back(line);

      try {
        // 3 parts = no members, 4 parts = with members
        if (parts.size() > 4 || parts.size() < 3) {
          throw invalid_argument("incorrect amount of parts in a line");
        }
        // stoi accepts "10abc" as 10 and gives an unclear message
        // so we check pos and throw our own message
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
        // If some book fails, we remove the session we just added
        // so the line is loaded fully or not at all
        // addSession adds to the end, so pop_back removes exactly it
        // throw; sends the same error to the outer catch
        try {
          if (parts.size() == 4 && parts[3] != "") {
            // Members are split by ';'
            while (parts[3].find(';') != string::npos) {
              string name = parts[3].substr(0, parts[3].find(';'));
              parts[3] = parts[3].substr(parts[3].find(';') + 1);
              book(parts[0], name);
            }
            // The last member (no ';' after it)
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
  // Saves in the same format load reads
  // A session without members ends with ',' (empty last field)
  void save(const string &filename) const {
    ofstream file{filename};
    if (!file)
      throw runtime_error("Cannot open " + filename + " for writing");

    println(file, "name,day,capacity,members");
    for (const auto &session : sessions_) {
      print(file, "{},{},{},", session.name, session.day, session.capacity);
      // ';' goes before every member except the first
      // so there is no ';' at the end
      for (size_t i = 0; i < session.attendees.size(); ++i) {
        if (i > 0) {
          print(file, ";");
        }
        print(file, "{}", session.attendees[i]);
      }
      println(file);
    }
  }
  // Writes all sessions as a JSON array
  // The format is fixed, so we write it by hand
  // "{{" and "}}" print a real brace, because {} is a placeholder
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
      // capacity is a number, so no quotes
      println(file, "    \"capacity\": {},", session.capacity);
      print(file, "    \"members\": [");
      for (size_t i = 0; i < session.attendees.size(); ++i) {
        if (i > 0)
          print(file, ", ");
        print(file, "\"{}\"", session.attendees[i]);
      }
      println(file, "]");
      // No comma after the last session, JSON doesn't allow it
      // s + 1 < size() is safe even if there are no sessions
      println(file, "  }}{}", s + 1 < sessions_.size() ? "," : "");
    }
    println(file, "]");
  }
};

// Menu: main only reads input and calls Gym
// all the rules are checked inside Gym
int main() {
  // Outer try: nothing can escape main
  try {
    Gym gym;
    gym.load(DATA_FILE);

    while (true) {
      println("\n1. List sessions\n2. Add session\n3. Book a place\n"
              "4. Cancel a booking\n5. Show the bookings of a member\n"
              "6. Save\n7. Export to JSON\n0. Exit (saves automatically)");
      int option = read_int("Option: ");

      // Inner try: shows "Error: ..." and the menu continues
      try {
        if (option == 0) {
          // Autosave before exit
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
