#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <ctime>
#include <algorithm>
#include <stdexcept>
#include <cctype>
#include <filesystem>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int SERVER_PORT = 8080;
const string STATIC_DIR = "public";

string currentTimestamp() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buf);
}

string randomToken() {
    static const char alphanum[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    string token = "tok-";
    for (int i = 0; i < 12; ++i) token += alphanum[rand() % (sizeof(alphanum) - 1)];
    return token;
}

class BankException : public exception {
    string msg;
public:
    explicit BankException(const string& m) : msg(m) {}
    const char* what() const noexcept override { return msg.c_str(); }
};

class InvalidAmountException : public BankException {
public:
    explicit InvalidAmountException() : BankException("Amount must be greater than zero.") {}
};

class InsufficientFundsException : public BankException {
public:
    InsufficientFundsException(double needed, double available)
        : BankException("Insufficient funds. Need Rs." + to_string((int)needed) + " but have Rs." + to_string((int)available) + ".") {}
};

class AuthException : public BankException {
public:
    explicit AuthException(const string& m) : BankException(m) {}
};

struct Transaction {
    string type;
    double amount;
    double balanceAfter;
    string timestamp;

    string serialize() const {
        return type + "|" + to_string(amount) + "|" + to_string(balanceAfter) + "|" + timestamp;
    }

    static Transaction deserialize(const string& line) {
        Transaction t;
        istringstream ss(line);
        string tok;
        getline(ss, tok, '|'); t.type = tok;
        getline(ss, tok, '|'); t.amount = stod(tok);
        getline(ss, tok, '|'); t.balanceAfter = stod(tok);
        getline(ss, tok, '|'); t.timestamp = tok;
        return t;
    }
};

class Account {
protected:
    string accountNumber;
    string ownerUsername;
    double balance;
    vector<Transaction> history;

public:
    Account(const string& accNo, const string& owner, double initBalance = 0.0)
        : accountNumber(accNo), ownerUsername(owner), balance(initBalance) {
        history.push_back({"CREATED", initBalance, initBalance, currentTimestamp()});
    }

    virtual ~Account() = default;
    virtual string accountType() const = 0;
    virtual void applyRules() = 0;

    string getAccountNumber() const { return accountNumber; }
    string getOwnerUsername() const { return ownerUsername; }
    double getBalance() const { return balance; }
    vector<Transaction> getHistory() const { return history; }

    Account& operator+=(double amount) {
        if (amount <= 0) throw InvalidAmountException();
        balance += amount;
        history.push_back({"DEPOSIT", amount, balance, currentTimestamp()});
        return *this;
    }

    Account& operator-=(double amount) {
        if (amount <= 0) throw InvalidAmountException();
        if (amount > balance) throw InsufficientFundsException(amount, balance);
        balance -= amount;
        history.push_back({"WITHDRAW", amount, balance, currentTimestamp()});
        return *this;
    }

    virtual string serialize() const {
        ostringstream ss;
        ss << accountType() << "|" << accountNumber << "|" << ownerUsername << "|" << fixed << setprecision(2) << balance << "|" << history.size();
        for (const auto& t : history) ss << "\n  TX:" << t.serialize();
        return ss.str();
    }

    void loadHistory(const vector<string>& lines) {
        history.clear();
        for (const auto& line : lines) history.push_back(Transaction::deserialize(line));
    }
};

class SavingsAccount : public Account {
    double interestRate;
    double minimumBalance;
public:
    SavingsAccount(const string& accNo, const string& owner, double initBalance = 500.0, double rate = 4.0, double minBal = 500.0)
        : Account(accNo, owner, initBalance), interestRate(rate), minimumBalance(minBal) {}

    string accountType() const override { return "SAVINGS"; }

    void applyRules() override {
        if (balance < minimumBalance) {
            balance -= 50;
            history.push_back({"PENALTY", 50, balance, currentTimestamp()});
        }
    }

    void applyInterest() {
        double interest = balance * (interestRate / 100.0);
        balance += interest;
        history.push_back({"INTEREST", interest, balance, currentTimestamp()});
    }

    SavingsAccount& operator-=(double amount) {
        if (amount <= 0) throw InvalidAmountException();
        double newBal = balance - amount;
        if (newBal < minimumBalance) throw BankException("Savings minimum balance would be breached.");
        balance = newBal;
        history.push_back({"WITHDRAW", amount, balance, currentTimestamp()});
        return *this;
    }
};

class CurrentAccount : public Account {
    double overdraftLimit;
public:
    CurrentAccount(const string& accNo, const string& owner, double initBalance = 0.0, double overdraft = 10000.0)
        : Account(accNo, owner, initBalance), overdraftLimit(overdraft) {}

    string accountType() const override { return "CURRENT"; }

    void applyRules() override {
        balance -= 100;
        history.push_back({"MAINT_FEE", 100, balance, currentTimestamp()});
    }

    CurrentAccount& operator-=(double amount) {
        if (amount <= 0) throw InvalidAmountException();
        if (balance - amount < -overdraftLimit) throw BankException("Overdraft limit exceeded.");
        balance -= amount;
        history.push_back({"WITHDRAW", amount, balance, currentTimestamp()});
        return *this;
    }
};

class User {
    string username;
    string password;
    string fullName;
    string email;
public:
    User() = default;
    User(const string& uname, const string& pwd, const string& name, const string& mail)
        : username(uname), password(pwd), fullName(name), email(mail) {}

    bool authenticate(const string& pwd) const { return password == pwd; }
    string getUsername() const { return username; }
    string getFullName() const { return fullName; }
    string getEmail() const { return email; }

    string serialize() const { return username + "|" + password + "|" + fullName + "|" + email; }

    static User deserialize(const string& line) {
        istringstream ss(line);
        string u, p, n, e;
        getline(ss, u, '|'); getline(ss, p, '|'); getline(ss, n, '|'); getline(ss, e, '|');
        return User(u, p, n, e);
    }
};

namespace FileHandler {
    const string USERS_FILE = "users.dat";
    const string ACCOUNTS_FILE = "accounts.dat";

    void saveUsers(const vector<User>& users) {
        ofstream ofs(USERS_FILE);
        for (const auto& u : users) ofs << u.serialize() << "\n";
    }

    vector<User> loadUsers() {
        vector<User> users;
        ifstream ifs(USERS_FILE);
        string line;
        while (getline(ifs, line)) if (!line.empty()) users.push_back(User::deserialize(line));
        return users;
    }

    void saveAccounts(const vector<Account*>& accounts) {
        ofstream ofs(ACCOUNTS_FILE);
        for (const auto* a : accounts) {
            ofs << a->accountType() << "|" << a->getAccountNumber() << "|" << a->getOwnerUsername() << "|" << fixed << setprecision(2) << a->getBalance() << "\n";
            ofs << a->serialize() << "\n---END---\n";
        }
    }

    vector<Account*> loadAccounts() {
        vector<Account*> accounts;
        ifstream ifs(ACCOUNTS_FILE);
        if (!ifs) return accounts;

        string line;
        while (getline(ifs, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            string type, accNo, owner, balStr;
            getline(ss, type, '|'); getline(ss, accNo, '|'); getline(ss, owner, '|'); getline(ss, balStr, '|');
            if (type.empty() || accNo.empty()) continue;

            double bal = 0.0;
            try { bal = stod(balStr); } catch (...) {}

            Account* acc = nullptr;
            if (type == "SAVINGS") acc = new SavingsAccount(accNo, owner, bal);
            else if (type == "CURRENT") acc = new CurrentAccount(accNo, owner, bal);

            vector<string> txLines;
            while (getline(ifs, line)) {
                if (line == "---END---") break;
                if (line.rfind("  TX:", 0) == 0) txLines.push_back(line.substr(5));
            }

            if (acc) {
                acc->loadHistory(txLines);
                accounts.push_back(acc);
            }
        }
        return accounts;
    }
}

struct Session {
    string token;
    string username;
};

class BankService {
    vector<User> users;
    vector<Account*> accounts;
    vector<Session> sessions;
    int accCounter;
public:
    BankService() : accCounter(1000) {
        users = FileHandler::loadUsers();
        accounts = FileHandler::loadAccounts();
        for (const auto* a : accounts) {
            try {
                int n = stoi(a->getAccountNumber().substr(3));
                if (n >= accCounter) accCounter = n + 1;
            } catch (...) {}
        }
    }

    ~BankService() {
        save();
        for (auto* a : accounts) delete a;
    }

    void save() {
        FileHandler::saveUsers(users);
        FileHandler::saveAccounts(accounts);
    }

    bool userExists(const string& username) const {
        for (const auto& u : users) if (u.getUsername() == username) return true;
        return false;
    }

    User* findUser(const string& username) {
        for (auto& u : users) if (u.getUsername() == username) return &u;
        return nullptr;
    }

    vector<Account*> myAccounts(const string& username) {
        vector<Account*> mine;
        for (auto* a : accounts) if (a->getOwnerUsername() == username) mine.push_back(a);
        return mine;
    }

    void registerUser(const string& fullName, const string& username, const string& email, const string& password) {
        if (fullName.empty() || username.empty() || password.empty()) throw AuthException("Please fill every required field.");
        if (password.size() < 4) throw AuthException("Password must be at least 4 characters.");
        if (userExists(username)) throw AuthException("Username already exists.");

        users.emplace_back(username, password, fullName, email);
        save();
    }

    string loginUser(const string& username, const string& password) {
        User* user = findUser(username);
        if (!user) throw AuthException("User does not exist.");
        if (!user->authenticate(password)) throw AuthException("Incorrect password.");

        string token = randomToken();
        sessions.push_back({token, username});
        return token;
    }

    bool validateSession(const string& token, string& usernameOut) {
        for (const auto& s : sessions) if (s.token == token) { usernameOut = s.username; return true; }
        return false;
    }

    string createAccount(const string& username, const string& type, double amount) {
        string accNo = "ACC" + to_string(accCounter++);
        Account* acc = nullptr;
        if (type == "savings") {
            if (amount < 500) throw BankException("Savings account needs a minimum deposit of Rs.500.");
            acc = new SavingsAccount(accNo, username, amount);
        } else if (type == "current") {
            acc = new CurrentAccount(accNo, username, amount);
        } else {
            throw BankException("Unsupported account type.");
        }
        accounts.push_back(acc);
        save();
        return accNo;
    }

    string deposit(const string& username, const string& accountNumber, double amount) {
        for (auto* a : accounts) {
            if (a->getOwnerUsername() == username && a->getAccountNumber() == accountNumber) {
                *a += amount;
                save();
                return to_string(a->getBalance());
            }
        }
        throw BankException("Account not found.");
    }

    string withdraw(const string& username, const string& accountNumber, double amount) {
        for (auto* a : accounts) {
            if (a->getOwnerUsername() == username && a->getAccountNumber() == accountNumber) {
                if (auto* sa = dynamic_cast<SavingsAccount*>(a)) {
                    *sa -= amount;
                } else if (auto* ca = dynamic_cast<CurrentAccount*>(a)) {
                    *ca -= amount;
                } else {
                    *a -= amount;
                }
                save();
                return to_string(a->getBalance());
            }
        }
        throw BankException("Account not found.");
    }

    string applyRules(const string& username) {
        for (auto* a : myAccounts(username)) {
            a->applyRules();
            if (auto* sa = dynamic_cast<SavingsAccount*>(a)) sa->applyInterest();
        }
        save();
        return "applied";
    }

    string listAccounts(const string& username) {
        ostringstream ss;
        ss << "[";
        auto mine = myAccounts(username);
        for (size_t i = 0; i < mine.size(); ++i) {
            auto* a = mine[i];
            ss << "{\"accountNumber\":\"" << a->getAccountNumber() << "\",\"type\":\"" << a->accountType() << "\",\"balance\":" << fixed << setprecision(2) << a->getBalance() << "}";
            if (i + 1 < mine.size()) ss << ",";
        }
        ss << "]";
        return ss.str();
    }

    string me(const string& username) {
        User* u = findUser(username);
        if (!u) throw AuthException("User not found.");
        ostringstream ss;
        ss << "{\"fullName\":\"" << u->getFullName() << "\",\"username\":\"" << u->getUsername() << "\",\"email\":\"" << u->getEmail() << "\"}";
        return ss.str();
    }
};

string trim(const string& input) {
    size_t start = 0;
    while (start < input.size() && isspace((unsigned char)input[start])) ++start;
    size_t end = input.size();
    while (end > start && isspace((unsigned char)input[end - 1])) --end;
    return input.substr(start, end - start);
}

string extractJsonString(const string& body, const string& key) {
    string needle = "\"" + key + "\":";
    size_t pos = body.find(needle);
    if (pos == string::npos) return "";
    pos += needle.size();
    while (pos < body.size() && isspace((unsigned char)body[pos])) ++pos;
    if (pos < body.size() && body[pos] == '"') {
        ++pos;
        size_t end = body.find('"', pos);
        if (end != string::npos) return body.substr(pos, end - pos);
    }
    return "";
}

double extractJsonNumber(const string& body, const string& key) {
    string needle = "\"" + key + "\":";
    size_t pos = body.find(needle);
    if (pos == string::npos) return 0.0;
    pos += needle.size();
    while (pos < body.size() && isspace((unsigned char)body[pos])) ++pos;
    size_t end = pos;
    while (end < body.size() && (isdigit((unsigned char)body[end]) || body[end] == '.' || body[end] == '-')) ++end;
    if (end > pos) return stod(body.substr(pos, end - pos));
    return 0.0;
}

string buildHttpResponse(int status, const string& contentType, const string& body) {
    ostringstream ss;
    ss << "HTTP/1.1 " << status << " OK\r\n";
    ss << "Content-Type: " << contentType << "\r\n";
    ss << "Content-Length: " << body.size() << "\r\n";
    ss << "Connection: close\r\n";
    ss << "Access-Control-Allow-Origin: *\r\n";
    ss << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    ss << "Access-Control-Allow-Headers: Content-Type\r\n";
    ss << "\r\n" << body;
    return ss.str();
}

string readFileText(const string& path) {
    ifstream ifs(path);
    if (!ifs) return "";
    ostringstream ss;
    ss << ifs.rdbuf();
    return ss.str();
}

string serveStaticFile(const string& path) {
    string fullPath = STATIC_DIR + path;
    if (path == "/") fullPath = STATIC_DIR + "/index.html";
    if (fullPath.find("..") != string::npos) return "";
    string content = readFileText(fullPath);
    if (content.empty()) return "";
    string ext = path.substr(path.find_last_of('.') + 1);
    if (ext == "css") return buildHttpResponse(200, "text/css; charset=utf-8", content);
    if (ext == "js") return buildHttpResponse(200, "application/javascript; charset=utf-8", content);
    return buildHttpResponse(200, "text/html; charset=utf-8", content);
}

void handleClient(SOCKET clientSocket, BankService& service) {
    char buffer[8192] = {};
    int received = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) {
        closesocket(clientSocket);
        return;
    }

    string request(buffer, received);
    string method, path;
    istringstream lines(request);
    string firstLine;
    getline(lines, firstLine);
    istringstream first(firstLine);
    first >> method >> path;

    if (method == "OPTIONS") {
        string resp = buildHttpResponse(200, "application/json", "");
        send(clientSocket, resp.c_str(), (int)resp.size(), 0);
        closesocket(clientSocket);
        return;
    }

    if (method == "GET" && path.rfind("/api/", 0) == 0) {
        string token;
        size_t q = path.find("?");
        if (q != string::npos) {
            string query = path.substr(q + 1);
            size_t eq = query.find("token=");
            if (eq != string::npos) token = query.substr(eq + 6);
            path = path.substr(0, q);
        }
        string username;
        try {
            if (!service.validateSession(token, username)) throw AuthException("Session expired.");
            if (path == "/api/me") {
                string body = service.me(username);
                send(clientSocket, buildHttpResponse(200, "application/json", body).c_str(), (int)buildHttpResponse(200, "application/json", body).size(), 0);
            } else if (path == "/api/accounts") {
                string body = service.listAccounts(username);
                send(clientSocket, buildHttpResponse(200, "application/json", body).c_str(), (int)buildHttpResponse(200, "application/json", body).size(), 0);
            } else {
                string body = "{}";
                send(clientSocket, buildHttpResponse(200, "application/json", body).c_str(), (int)buildHttpResponse(200, "application/json", body).size(), 0);
            }
        } catch (const exception& e) {
            string body = "{\"error\":\"" + string(e.what()) + "\"}";
            send(clientSocket, buildHttpResponse(401, "application/json", body).c_str(), (int)buildHttpResponse(401, "application/json", body).size(), 0);
        }
        closesocket(clientSocket);
        return;
    }

    if (method == "POST" && path.rfind("/api/", 0) == 0) {
        size_t headerEnd = request.find("\r\n\r\n");
        string body = headerEnd == string::npos ? "" : request.substr(headerEnd + 4);
        string responseBody;
        string username;

        try {
            if (path == "/api/register") {
                string fullName = extractJsonString(body, "fullName");
                string username = extractJsonString(body, "username");
                string email = extractJsonString(body, "email");
                string password = extractJsonString(body, "password");
                service.registerUser(fullName, username, email, password);
                responseBody = "{\"status\":\"ok\"}";
            } else if (path == "/api/login") {
                string username = extractJsonString(body, "username");
                string password = extractJsonString(body, "password");
                string token = service.loginUser(username, password);
                responseBody = "{\"token\":\"" + token + "\"}";
            } else {
                string token = extractJsonString(body, "token");
                if (!service.validateSession(token, username)) throw AuthException("Session expired.");
                if (path == "/api/accounts") {
                    string type = extractJsonString(body, "type");
                    double amount = extractJsonNumber(body, "amount");
                    string accNo = service.createAccount(username, type, amount);
                    responseBody = "{\"accountNumber\":\"" + accNo + "\"}";
                } else if (path == "/api/deposit") {
                    string accountNumber = extractJsonString(body, "accountNumber");
                    double amount = extractJsonNumber(body, "amount");
                    string balance = service.deposit(username, accountNumber, amount);
                    responseBody = "{\"balance\":" + balance + "}";
                } else if (path == "/api/withdraw") {
                    string accountNumber = extractJsonString(body, "accountNumber");
                    double amount = extractJsonNumber(body, "amount");
                    string balance = service.withdraw(username, accountNumber, amount);
                    responseBody = "{\"balance\":" + balance + "}";
                } else if (path == "/api/apply-rules") {
                    responseBody = "{\"status\":\"" + service.applyRules(username) + "\"}";
                } else {
                    responseBody = "{}";
                }
            }
            string resp = buildHttpResponse(200, "application/json", responseBody);
            send(clientSocket, resp.c_str(), (int)resp.size(), 0);
        } catch (const exception& e) {
            string body = "{\"error\":\"" + string(e.what()) + "\"}";
            string resp = buildHttpResponse(400, "application/json", body);
            send(clientSocket, resp.c_str(), (int)resp.size(), 0);
        }
        closesocket(clientSocket);
        return;
    }

    if (method == "GET") {
        string resp = serveStaticFile(path);
        if (resp.empty()) {
            resp = buildHttpResponse(404, "text/plain", "Not found");
        }
        send(clientSocket, resp.c_str(), (int)resp.size(), 0);
        closesocket(clientSocket);
        return;
    }

    string resp = buildHttpResponse(404, "text/plain", "Not found");
    send(clientSocket, resp.c_str(), (int)resp.size(), 0);
    closesocket(clientSocket);
}

int main() {
    srand((unsigned)time(nullptr));
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup failed" << endl;
        return 1;
    }

    if (!filesystem::exists(STATIC_DIR)) filesystem::create_directories(STATIC_DIR);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        cerr << "Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(SERVER_PORT);

    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, "1", sizeof(int));
    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR) {
        cerr << "Bind failed" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 10) == SOCKET_ERROR) {
        cerr << "Listen failed" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Banking server is running at http://localhost:" << SERVER_PORT << endl;
    BankService service;

    while (true) {
        sockaddr_in clientAddr{};
        int clientAddrSize = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, reinterpret_cast<sockaddr*>(&clientAddr), &clientAddrSize);
        if (clientSocket == INVALID_SOCKET) continue;
        thread t([clientSocket, &service]() { handleClient(clientSocket, service); });
        t.detach();
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
