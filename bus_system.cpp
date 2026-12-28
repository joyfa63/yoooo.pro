#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <ctime>

using namespace std;

// Bus Transportation Management System
// Compile: g++ -std=c++17 bus_system.cpp -o bus_system

struct User {
    int id;
    string username, password, role; // admin, driver, passenger
    bool active = true;
};

struct Stop {
    int id;
    string name;
};

struct Route {
    int id;
    string origin, destination;
    vector<Stop> stops;
    bool active = true;
};

struct Bus {
    int id;
    string plate, model;
    int capacity;
    bool active = true;
    string fault;
};

struct Schedule {
    int id, routeId;
    string date, departure, arrival;
    bool active = true;
};

struct Trip {
    int id, scheduleId, busId, driverId;
    string status = "Scheduled";
};

struct TransportRequest {
    int id, requesterId;
    string details, status = "Pending";
};

struct Feedback {
    int id, userId;
    string message, reply, status = "New";
};

struct Announcement {
    int id;
    string title, message, targetGroup;
    bool published = false;
};

class TransportSystem {
    vector<User> users;
    vector<Route> routes;
    vector<Bus> buses;
    vector<Schedule> schedules;
    vector<Trip> trips;
    vector<TransportRequest> requests;
    vector<Feedback> feedback;
    vector<Announcement> announcements;
    int nextRoute = 1, nextStop = 1, nextBus = 1, nextSchedule = 1;
    int nextTrip = 1, nextRequest = 1, nextFeedback = 1, nextAnnouncement = 1;
    int nextUser = 1;

    int readInt(const string& prompt) {
        int value;
        while (true) {
            cout << prompt;
            if (cin >> value) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return value;
            }
            cout << "Please enter a valid number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    string readLine(const string& prompt) {
        string value;
        cout << prompt;
        getline(cin, value);
        return value;
    }

    User* findUser(int id) {
        for (auto& u : users) if (u.id == id) return &u;
        return nullptr;
    }
    Route* findRoute(int id) {
        for (auto& r : routes) if (r.id == id) return &r;
        return nullptr;
    }
    Bus* findBus(int id) {
        for (auto& b : buses) if (b.id == id) return &b;
        return nullptr;
    }
    Schedule* findSchedule(int id) {
        for (auto& s : schedules) if (s.id == id) return &s;
        return nullptr;
    }
    Trip* findTrip(int id) {
        for (auto& t : trips) if (t.id == id) return &t;
        return nullptr;
    }

    bool driverBooked(int driverId, int scheduleId, int exceptTrip = -1) {
        for (const auto& t : trips)
            if (t.id != exceptTrip && t.driverId == driverId &&
                t.scheduleId == scheduleId && t.status != "Cancelled") return true;
        return false;
    }
    bool busBooked(int busId, int scheduleId, int exceptTrip = -1) {
        for (const auto& t : trips)
            if (t.id != exceptTrip && t.busId == busId &&
                t.scheduleId == scheduleId && t.status != "Cancelled") return true;
        return false;
    }

    void seed() {
        users.push_back({nextUser++, "admin", "admin123", "admin", true});
        users.push_back({nextUser++, "driver", "driver123", "driver", true});
        users.push_back({nextUser++, "passenger", "pass123", "passenger", true});
        int rid = nextRoute++;
        routes.push_back({rid, "Addis Ababa", "Adama",
                          {{nextStop++, "Bole"}, {nextStop++, "Megenagna"}}, true});
        buses.push_back({nextBus++, "AA-12345", "City Bus", 50, true, ""});
        schedules.push_back({nextSchedule++, rid, "2026-12-30", "08:00", "10:00", true});
    }

    void showRoutes() const {
        cout << "\n--- Routes ---\n";
        for (const auto& r : routes) if (r.active) {
            cout << "ID " << r.id << ": " << r.origin << " -> " << r.destination << "\n  Stops: ";
            for (const auto& s : r.stops) cout << s.name << " ";
            cout << "\n";
        }
    }

    void showSchedules() const {
        cout << "\n--- Schedules ---\n";
        for (const auto& s : schedules) if (s.active) {
            const Route* r = nullptr;
            for (const auto& x : routes) if (x.id == s.routeId) r = &x;
            cout << "ID " << s.id << " | Route " << s.routeId;
            if (r) cout << " (" << r->origin << " -> " << r->destination << ")";
            cout << " | " << s.date << " | " << s.departure << "-" << s.arrival << "\n";
        }
    }

    void login() {
        cout << "\n=== Login ===\n";
        string username = readLine("Username: ");
        string password = readLine("Password: ");
        for (auto& u : users) {
            if (u.username == username && u.password == password && u.active) {
                cout << "Welcome, " << u.username << " (" << u.role << ").\n";
                if (u.role == "admin") adminMenu(u);
                else if (u.role == "driver") driverMenu(u);
                else passengerMenu(u);
                return;
            }
        }
        cout << "Invalid credentials or inactive account.\n";
    }

    // FR4: Add, update, deactivate routes and manage stops.
    void manageRoutes() {
        while (true) {
            cout << "\n1.Add route 2.Update route 3.Deactivate route 4.Add stop 5.Remove stop 6.List 0.Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) {
                Route r;
                r.id = nextRoute++;
                r.origin = readLine("Origin: ");
                r.destination = readLine("Destination: ");
                routes.push_back(r);
                cout << "Route created. ID=" << r.id << "\n";
            } else if (c == 2) {
                int id = readInt("Route ID: ");
                Route* r = findRoute(id);
                if (!r || !r->active) { cout << "Route not found.\n"; continue; }
                r->origin = readLine("New origin: ");
                r->destination = readLine("New destination: ");
                cout << "Route updated.\n";
            } else if (c == 3) {
                int id = readInt("Route ID: ");
                Route* r = findRoute(id);
                if (r) { r->active = false; cout << "Route deactivated.\n"; }
                else cout << "Route not found.\n";
            } else if (c == 4) {
                int id = readInt("Route ID: ");
                Route* r = findRoute(id);
                if (!r || !r->active) { cout << "Route not found.\n"; continue; }
                r->stops.push_back({nextStop++, readLine("Stop name: ")});
                cout << "Stop added.\n";
            } else if (c == 5) {
                int id = readInt("Route ID: ");
                Route* r = findRoute(id);
                if (!r) { cout << "Route not found.\n"; continue; }
                int sid = readInt("Stop ID: ");
                auto it = remove_if(r->stops.begin(), r->stops.end(),
                                    [sid](const Stop& s){ return s.id == sid; });
                if (it != r->stops.end()) { r->stops.erase(it, r->stops.end()); cout << "Stop removed.\n"; }
                else cout << "Stop not found.\n";
            } else if (c == 6) showRoutes();
        }
    }

    // FR2 and FR5: View and manage schedules.
    void manageSchedules() {
        while (true) {
            cout << "\n1.Create schedule 2.Update schedule 3.Cancel schedule 4.View/search 0.Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) {
                showRoutes();
                Schedule s;
                s.id = nextSchedule++;
                s.routeId = readInt("Route ID: ");
                if (!findRoute(s.routeId) || !findRoute(s.routeId)->active) {
                    cout << "Invalid route.\n"; continue;
                }
                s.date = readLine("Date (YYYY-MM-DD): ");
                s.departure = readLine("Departure time: ");
                s.arrival = readLine("Arrival time: ");
                schedules.push_back(s);
                cout << "Schedule created. ID=" << s.id << "\n";
            } else if (c == 2) {
                int id = readInt("Schedule ID: ");
                Schedule* s = findSchedule(id);
                if (!s || !s->active) { cout << "Schedule not found.\n"; continue; }
                s->date = readLine("New date: ");
                s->departure = readLine("New departure: ");
                s->arrival = readLine("New arrival: ");
                cout << "Schedule updated.\n";
            } else if (c == 3) {
                int id = readInt("Schedule ID: ");
                Schedule* s = findSchedule(id);
                if (s) { s->active = false; cout << "Schedule cancelled.\n"; }
                else cout << "Schedule not found.\n";
            } else if (c == 4) {
                string date = readLine("Date to filter (blank = all): ");
                for (const auto& s : schedules) if (s.active && (date.empty() || s.date == date))
                    cout << "ID " << s.id << " Route " << s.routeId << " " << s.date
                         << " " << s.departure << "-" << s.arrival << "\n";
            }
        }
    }

    // FR3: Search by origin, destination or stop.
    void searchRoute() {
        string key = readLine("Enter origin, destination or stop to search: ");
        bool found = false;
        for (const auto& r : routes) if (r.active) {
            bool match = r.origin.find(key) != string::npos ||
                         r.destination.find(key) != string::npos;
            for (const auto& s : r.stops)
                if (s.name.find(key) != string::npos) match = true;
            if (match) {
                found = true;
                cout << "Route " << r.id << ": " << r.origin << " -> " << r.destination << " Stops: ";
                for (const auto& s : r.stops) cout << s.name << " ";
                cout << "\n";
            }
        }
        if (!found) cout << "No matching route found.\n";
    }

    // FR9: Manage buses.
    void manageBuses() {
        while (true) {
            cout << "\n1.Add bus 2.View buses 3.Update bus 4.Deactivate bus 0.Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) {
                Bus b;
                b.id = nextBus++;
                b.plate = readLine("Plate number: ");
                b.model = readLine("Model: ");
                b.capacity = readInt("Capacity: ");
                buses.push_back(b);
                cout << "Bus added. ID=" << b.id << "\n";
            } else if (c == 2) {
                for (const auto& b : buses)
                    cout << b.id << " | " << b.plate << " | " << b.model << " | Capacity "
                         << b.capacity << " | " << (b.active ? "Active" : "Inactive")
                         << " | Fault: " << b.fault << "\n";
            } else if (c == 3) {
                int id = readInt("Bus ID: ");
                Bus* b = findBus(id);
                if (!b) { cout << "Bus not found.\n"; continue; }
                b->plate = readLine("New plate: ");
                b->model = readLine("New model: ");
                b->capacity = readInt("New capacity: ");
                cout << "Bus updated.\n";
            } else if (c == 4) {
                int id = readInt("Bus ID: ");
                Bus* b = findBus(id);
                if (b) { b->active = false; cout << "Bus deactivated.\n"; }
                else cout << "Bus not found.\n";
            }
        }
    }

    // FR10: Assign available driver and bus; prevent double booking.
    void assignTrip() {
        showSchedules();
        int sid = readInt("Schedule ID: ");
        Schedule* s = findSchedule(sid);
        if (!s || !s->active) { cout << "Invalid schedule.\n"; return; }
        cout << "\nAvailable buses:\n";
        for (const auto& b : buses)
            if (b.active && b.fault.empty() && !busBooked(b.id, sid))
                cout << b.id << " " << b.plate << "\n";
        int bid = readInt("Bus ID: ");
        Bus* b = findBus(bid);
        if (!b || !b->active || !b->fault.empty() || busBooked(bid, sid)) {
            cout << "Bus unavailable or already booked.\n"; return;
        }
        cout << "\nActive drivers:\n";
        for (const auto& u : users)
            if (u.active && u.role == "driver" && !driverBooked(u.id, sid))
                cout << u.id << " " << u.username << "\n";
        int did = readInt("Driver user ID: ");
        User* d = findUser(did);
        if (!d || !d->active || d->role != "driver" || driverBooked(did, sid)) {
            cout << "Driver unavailable or already booked.\n"; return;
        }
        trips.push_back({nextTrip++, sid, bid, did, "Scheduled"});
        cout << "Trip assigned. Trip ID=" << trips.back().id << "\n";
    }

    // FR6 and FR7: View assigned trips and update status.
    void viewTrips(int driverId = -1) const {
        cout << "\n--- Trips ---\n";
        for (const auto& t : trips) if (driverId == -1 || t.driverId == driverId) {
            const Schedule* s = nullptr;
            const Bus* b = nullptr;
            for (const auto& x : schedules) if (x.id == t.scheduleId) s = &x;
            for (const auto& x : buses) if (x.id == t.busId) b = &x;
            cout << "Trip " << t.id << " | Schedule " << t.scheduleId;
            if (s) cout << " | " << s->date << " " << s->departure;
            cout << " | Bus " << (b ? b->plate : "unknown")
                 << " | Driver " << t.driverId << " | Status: " << t.status << "\n";
        }
    }

    void updateTripStatus(int driverId = -1) {
        viewTrips(driverId);
        int id = readInt("Trip ID: ");
        Trip* t = findTrip(id);
        if (!t || (driverId != -1 && t->driverId != driverId)) {
            cout << "Trip not found or not assigned to you.\n"; return;
        }
        cout << "1.Started 2.Delayed 3.Completed 4.Cancelled\n";
        int c = readInt("New status: ");
        const string statuses[] = {"", "Started", "Delayed", "Completed", "Cancelled"};
        if (c >= 1 && c <= 4) { t->status = statuses[c]; cout << "Trip status updated.\n"; }
        else cout << "Invalid status.\n";
    }

    // FR8: Record bus fault and notify by recording a follow-up item.
    void reportBusProblem(int userId) {
        int id = readInt("Bus ID: ");
        Bus* b = findBus(id);
        if (!b) { cout << "Bus not found.\n"; return; }
        b->fault = readLine("Describe the bus problem: ");
        cout << "Fault recorded for bus " << b->plate
             << ". Notification queued for administrator follow-up.\n";
        (void)userId;
    }

    // FR11: Create, update, deactivate users and assign roles.
    void manageUsers() {
        while (true) {
            cout << "\n1.Create user 2.List users 3.Update user 4.Deactivate user 0.Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) {
                User u;
                u.id = nextUser++;
                u.username = readLine("Username: ");
                u.password = readLine("Password: ");
                u.role = readLine("Role (admin/driver/passenger): ");
                if (u.role != "admin" && u.role != "driver" && u.role != "passenger") {
                    cout << "Invalid role. User not created.\n"; continue;
                }
                users.push_back(u);
                cout << "User created. ID=" << u.id << "\n";
            } else if (c == 2) {
                for (const auto& u : users)
                    cout << u.id << " " << u.username << " " << u.role << " "
                         << (u.active ? "Active" : "Inactive") << "\n";
            } else if (c == 3) {
                int id = readInt("User ID: ");
                User* u = findUser(id);
                if (!u) { cout << "User not found.\n"; continue; }
                u->username = readLine("New username: ");
                u->password = readLine("New password: ");
                string role = readLine("New role (admin/driver/passenger): ");
                if (role == "admin" || role == "driver" || role == "passenger") u->role = role;
                cout << "User updated.\n";
            } else if (c == 4) {
                int id = readInt("User ID: ");
                User* u = findUser(id);
                if (u && u->username != "admin") { u->active = false; cout << "User deactivated.\n"; }
                else cout << "User not found or protected account.\n";
            }
        }
    }

    // FR12: Approve or reject transport requests.
    void manageRequests() {
        for (const auto& r : requests)
            cout << "Request " << r.id << " by user " << r.requesterId
                 << " | " << r.details << " | " << r.status << "\n";
        int id = readInt("Request ID to process: ");
        for (auto& r : requests) if (r.id == id) {
            cout << "1.Approve 2.Reject\n";
            int c = readInt("Choice: ");
            if (c == 1) r.status = "Approved";
            else if (c == 2) r.status = "Rejected";
            else { cout << "Invalid choice.\n"; return; }
            cout << "Decision saved; requester will see the updated status on login.\n";
            return;
        }
        cout << "Request not found.\n";
    }

    // FR13 and FR14: Submit, review and respond to feedback.
    void reviewFeedback() {
        for (const auto& f : feedback)
            cout << "Feedback " << f.id << " user " << f.userId << " | "
                 << f.message << " | Status: " << f.status << " | Reply: " << f.reply << "\n";
        int id = readInt("Feedback ID: ");
        for (auto& f : feedback) if (f.id == id) {
            f.reply = readLine("Reply: ");
            f.status = readLine("New status (In Progress/Resolved): ");
            cout << "Feedback updated.\n";
            return;
        }
        cout << "Feedback not found.\n";
    }

    // FR15: Generate period reports (date range compared as YYYY-MM-DD strings).
    void reports() {
        string from = readLine("Start date (YYYY-MM-DD): ");
        string to = readLine("End date (YYYY-MM-DD): ");
        cout << "\n=== REPORT: " << from << " to " << to << " ===\n";
        cout << "\nTrips:\n";
        for (const auto& t : trips) {
            const Schedule* s = nullptr;
            for (const auto& x : schedules) if (x.id == t.scheduleId) s = &x;
            if (s && s->date >= from && s->date <= to)
                cout << "Trip " << t.id << " Bus " << t.busId << " Driver " << t.driverId
                     << " Status " << t.status << " Date " << s->date << "\n";
        }
        cout << "\nBuses and faults:\n";
        for (const auto& b : buses)
            cout << b.id << " " << b.plate << " " << (b.fault.empty() ? "No fault" : b.fault) << "\n";
        cout << "\nFeedback:\n";
        for (const auto& f : feedback)
            cout << f.id << " " << f.status << " " << f.message << "\n";
    }

    // FR16 and FR17: Publish announcements to a selected group.
    void manageAnnouncements() {
        while (true) {
            cout << "\n1.Create announcement 2.Publish announcement 3.List announcements 0.Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) {
                Announcement a;
                a.id = nextAnnouncement++;
                a.title = readLine("Title: ");
                a.message = readLine("Message: ");
                a.targetGroup = readLine("Target group (all/driver/passenger/admin): ");
                announcements.push_back(a);
                cout << "Announcement saved as draft. ID=" << a.id << "\n";
            } else if (c == 2) {
                int id = readInt("Announcement ID: ");
                for (auto& a : announcements) if (a.id == id) {
                    a.published = true;
                    cout << "Announcement published. It will appear to the selected group.\n";
                    break;
                }
            } else if (c == 3) {
                for (const auto& a : announcements)
                    cout << a.id << " [" << (a.published ? "Published" : "Draft") << "] "
                         << a.title << " -> " << a.targetGroup << "\n";
            }
        }
    }

    void showNotifications(const User& user) const {
        cout << "\n--- Notifications ---\n";
        for (const auto& a : announcements)
            if (a.published && (a.targetGroup == "all" || a.targetGroup == user.role))
                cout << "[Announcement] " << a.title << ": " << a.message << "\n";
        for (const auto& r : requests)
            if (r.requesterId == user.id && r.status != "Pending")
                cout << "[Request " << r.id << "] Decision: " << r.status << "\n";
        for (const auto& f : feedback)
            if (f.userId == user.id && !f.reply.empty())
                cout << "[Feedback " << f.id << "] Reply: " << f.reply << "\n";
    }

    void adminMenu(User& user) {
        while (true) {
            cout << "\n=== ADMIN MENU ===\n"
                 << "1.Manage routes/stops 2.Manage schedules 3.Search route\n"
                 << "4.Manage buses 5.Assign driver and bus 6.View trips\n"
                 << "7.Update trip status 8.Manage users 9.Process transport requests\n"
                 << "10.Review feedback 11.Generate reports 12.Announcements\n"
                 << "13.View notifications 0.Logout\n";
            int c = readInt("Choice: ");
            switch (c) {
                case 1: manageRoutes(); break;
                case 2: manageSchedules(); break;
                case 3: searchRoute(); break;
                case 4: manageBuses(); break;
                case 5: assignTrip(); break;
                case 6: viewTrips(); break;
                case 7: updateTripStatus(); break;
                case 8: manageUsers(); break;
                case 9: manageRequests(); break;
                case 10: reviewFeedback(); break;
                case 11: reports(); break;
                case 12: manageAnnouncements(); break;
                case 13: showNotifications(user); break;
                case 0: return;
                default: cout << "Invalid choice.\n";
            }
        }
    }

    void driverMenu(User& user) {
        while (true) {
            cout << "\n=== DRIVER MENU ===\n1.View assigned trips 2.Update trip status"
                 << "\n3.Report bus problem 4.View notifications 0.Logout\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) viewTrips(user.id);
            else if (c == 2) updateTripStatus(user.id);
            else if (c == 3) reportBusProblem(user.id);
            else if (c == 4) showNotifications(user);
            else cout << "Invalid choice.\n";
        }
    }

    void passengerMenu(User& user) {
        while (true) {
            cout << "\n=== PASSENGER MENU ===\n1.View schedules 2.Search route"
                 << "\n3.Submit transport request 4.Submit feedback"
                 << "\n5.View notifications 0.Logout\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) showSchedules();
            else if (c == 2) searchRoute();
            else if (c == 3) {
                requests.push_back({nextRequest++, user.id, readLine("Request details: "), "Pending"});
                cout << "Transport request submitted.\n";
            } else if (c == 4) {
                feedback.push_back({nextFeedback++, user.id, readLine("Feedback/complaint: "), "", "New"});
                cout << "Feedback submitted.\n";
            } else if (c == 5) showNotifications(user);
            else cout << "Invalid choice.\n";
        }
    }

public:
    TransportSystem() { seed(); }

    void run() {
        while (true) {
            cout << "\n====================================\n"
                 << " BUS TRANSPORTATION MANAGEMENT SYSTEM\n"
                 << "====================================\n"
                 << "1.Login 0.Exit\n";
            int c = readInt("Choice: ");
            if (c == 0) { cout << "Goodbye.\n"; break; }
            if (c == 1) login();
            else cout << "Invalid choice.\n";
        }
    }
};

int main() {
    TransportSystem system;
    system.run();
    return 0;
}
