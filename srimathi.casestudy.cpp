/*  Blood Bank Donor and Blood Inventory Management System
    Concepts: classes, inheritance, polymorphism, encapsulation,
              STL vector & map, file handling, exception handling,
              operator overloading, static members, templates      */
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <map>
#include <string>
#include <ctime>
#include <stdexcept>
#include <limits>
using namespace std;

/* ---------------- Class 1 : Date ---------------- */
class Date
{
    int d, m, y;

public:
    Date(int dd = 1, int mm = 1, int yy = 2000) : d(dd), m(mm), y(yy) {}
    static Date today()
    {
        time_t t = time(nullptr);
        tm *lt = localtime(&t);
        return Date(lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900);
    }
    static Date parse(const string &s)
    { // "DD-MM-YYYY"
        int dd, mm, yy;
        char c1, c2;
        stringstream ss(s);
        if (!(ss >> dd >> c1 >> mm >> c2 >> yy) || dd < 1 || dd > 31 || mm < 1 || mm > 12)
            throw invalid_argument("Invalid date format (use DD-MM-YYYY)");
        return Date(dd, mm, yy);
    }
    long toDays() const
    { // days since civil epoch
        int yy = y - (m <= 2), mm = m <= 2 ? m + 9 : m - 3;
        long era = yy / 400, yoe = yy - era * 400;
        long doy = (153 * mm + 2) / 5 + d - 1;
        return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy;
    }
    Date addDays(int n) const
    {
        long z = toDays() + n, era = z / 146097, doe = z - era * 146097;
        long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        long mp = (5 * doy + 2) / 153;
        int dd = doy - (153 * mp + 2) / 5 + 1, mm = mp < 10 ? mp + 3 : mp - 9;
        return Date(dd, mm, yoe + era * 400 + (mm <= 2));
    }
    int operator-(const Date &o) const { return toDays() - o.toDays(); } // operator overloading
    bool operator<(const Date &o) const { return toDays() < o.toDays(); }
    string str() const
    {
        ostringstream os;
        os << setfill('0') << setw(2) << d << '-' << setw(2) << m << '-' << y;
        return os.str();
    }
};

/* ---------------- Class 2 : Person (abstract base) ---------------- */
class Person
{
protected:
    string name, phone;
    int age;

public:
    Person(string n = "", int a = 0, string p = "") : name(n), phone(p), age(a) {}
    virtual ~Person() {}
    virtual void display() const = 0; // pure virtual -> abstraction
    string getName() const { return name; }
};

/* ---------------- Class 3 : Donor (derived) ---------------- */
class Donor : public Person
{
    int id;
    string bloodGroup, lastDonation; // "NA" if never donated
    int donationCount;

public:
    static const int GAP_DAYS = 90; // min gap between donations
    Donor() : Person(), id(0), donationCount(0) {}
    Donor(int i, string n, int a, string bg, string p, string last = "NA", int cnt = 0)
        : Person(n, a, p), id(i), bloodGroup(bg), lastDonation(last), donationCount(cnt) {}

    int getId() const { return id; }
    string getGroup() const { return bloodGroup; }
    bool isEligible(const Date &today) const
    {
        if (age < 18 || age > 65)
            return false;
        if (lastDonation == "NA")
            return true;
        return (today - Date::parse(lastDonation)) >= GAP_DAYS;
    }
    void recordDonation(const Date &dt)
    {
        lastDonation = dt.str();
        donationCount++;
    }

    void display() const override
    { // runtime polymorphism
        cout << left << setw(6) << id << setw(18) << name << setw(5) << age
             << setw(6) << bloodGroup << setw(13) << phone << setw(12) << lastDonation
             << donationCount << '\n';
    }
    string serialize() const
    {
        return to_string(id) + "|" + name + "|" + to_string(age) + "|" + bloodGroup + "|" +
               phone + "|" + lastDonation + "|" + to_string(donationCount);
    }
    static Donor deserialize(const string &line)
    {
        vector<string> f;
        string tok;
        stringstream ss(line);
        while (getline(ss, tok, '|'))
            f.push_back(tok);
        if (f.size() != 7)
            throw runtime_error("Corrupt donor record");
        return Donor(stoi(f[0]), f[1], stoi(f[2]), f[3], f[4], f[5], stoi(f[6]));
    }
    friend ostream &operator<<(ostream &os, const Donor &d)
    { // friend operator
        os << d.name << " (ID " << d.id << ", " << d.bloodGroup << ")";
        return os;
    }
};

/* ---------------- Class 4 : BloodUnit ---------------- */
class BloodUnit
{
    int unitId, donorId;
    string group, collected, expiry;

public:
    static const int SHELF_LIFE = 35; // days (whole blood, CPDA-1)
    BloodUnit(int u, int d, string g, string c, string e)
        : unitId(u), donorId(d), group(g), collected(c), expiry(e) {}
    int getUnitId() const { return unitId; }
    string getGroup() const { return group; }
    string getExpiry() const { return expiry; }
    bool isExpired(const Date &today) const { return Date::parse(expiry) < today; }
    void display() const
    {
        cout << left << setw(8) << unitId << setw(9) << donorId << setw(7) << group
             << setw(13) << collected << expiry << '\n';
    }
    string serialize() const
    {
        return to_string(unitId) + "|" + to_string(donorId) + "|" + group + "|" +
               collected + "|" + expiry;
    }
    static BloodUnit deserialize(const string &line)
    {
        vector<string> f;
        string tok;
        stringstream ss(line);
        while (getline(ss, tok, '|'))
            f.push_back(tok);
        if (f.size() != 5)
            throw runtime_error("Corrupt unit record");
        return BloodUnit(stoi(f[0]), stoi(f[1]), f[2], f[3], f[4]);
    }
};

/* ---------------- Class 5 : Inventory (map<group, vector<unit>>) ---------------- */
class Inventory
{
    map<string, vector<BloodUnit>> stock;
    int nextUnitId;

public:
    Inventory() : nextUnitId(5001)
    {
        for (string g : {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"})
            stock[g];
    }
    void addUnit(int donorId, const string &g, const Date &dt)
    {
        stock[g].push_back(BloodUnit(nextUnitId++, donorId, g, dt.str(),
                                     dt.addDays(BloodUnit::SHELF_LIFE).str()));
    }
    void loadUnit(const BloodUnit &u)
    {
        stock[u.getGroup()].push_back(u);
        if (u.getUnitId() >= nextUnitId)
            nextUnitId = u.getUnitId() + 1;
    }
    int available(const string &g) const
    {
        auto it = stock.find(g);
        return it == stock.end() ? 0 : (int)it->second.size();
    }
    vector<int> issue(const string &g, int qty)
    { // FIFO: oldest unit issued first
        if (available(g) < qty)
            throw runtime_error("Insufficient stock of " + g +
                                " (available: " + to_string(available(g)) + ")");
        vector<int> issued;
        vector<BloodUnit> &v = stock[g];
        for (int i = 0; i < qty; i++)
            issued.push_back(v[i].getUnitId());
        v.erase(v.begin(), v.begin() + qty);
        return issued;
    }
    int removeExpired(const Date &today)
    {
        int removed = 0;
        for (auto &p : stock)
            for (auto it = p.second.begin(); it != p.second.end();)
                if (it->isExpired(today))
                {
                    it = p.second.erase(it);
                    removed++;
                }
                else
                    ++it;
        return removed;
    }
    void showSummary() const
    {
        cout << "\n  Group   Units   Status\n  -----------------------\n";
        for (const auto &p : stock)
            cout << "  " << left << setw(8) << p.first << setw(8) << p.second.size()
                 << (p.second.size() == 0 ? "OUT" : p.second.size() < 3 ? "LOW"
                                                                        : "OK")
                 << '\n';
    }
    void showUnits() const
    {
        cout << left << setw(8) << "Unit" << setw(9) << "Donor" << setw(7) << "Group"
             << setw(13) << "Collected" << "Expiry\n"
             << string(48, '-') << '\n';
        for (const auto &p : stock)
            for (const auto &u : p.second)
                u.display();
    }
    const map<string, vector<BloodUnit>> &getStock() const { return stock; }
};

/* ---------------- Class 6 : DonorRegistry (vector + map index) ---------------- */
class DonorRegistry
{
    vector<Donor> donors;
    map<int, size_t> index; // donorId -> position in vector
    int nextId;
    void rebuildIndex()
    {
        index.clear();
        for (size_t i = 0; i < donors.size(); i++)
            index[donors[i].getId()] = i;
    }

public:
    DonorRegistry() : nextId(101) {}
    int add(const string &n, int a, const string &bg, const string &p)
    {
        donors.push_back(Donor(nextId, n, a, bg, p));
        index[nextId] = donors.size() - 1;
        return nextId++;
    }
    void load(const Donor &d)
    {
        donors.push_back(d);
        index[d.getId()] = donors.size() - 1;
        if (d.getId() >= nextId)
            nextId = d.getId() + 1;
    }
    Donor *find(int id)
    {
        auto it = index.find(id);
        return it == index.end() ? nullptr : &donors[it->second];
    }
    bool remove(int id)
    {
        auto it = index.find(id);
        if (it == index.end())
            return false;
        donors.erase(donors.begin() + it->second);
        rebuildIndex();
        return true;
    }
    vector<Donor> byGroup(const string &g) const
    {
        vector<Donor> r;
        for (const auto &d : donors)
            if (d.getGroup() == g)
                r.push_back(d);
        return r;
    }
    const vector<Donor> &all() const { return donors; }
};

/* ---------------- Class 7 : FileManager (file handling) ---------------- */
class FileManager
{
    string donorFile, stockFile, logFile;

public:
    FileManager(string df, string sf, string lf) : donorFile(df), stockFile(sf), logFile(lf) {}
    void load(DonorRegistry &reg, Inventory &inv)
    {
        ifstream fin(donorFile);
        string line;
        while (getline(fin, line))
            if (!line.empty())
            {
                try
                {
                    reg.load(Donor::deserialize(line));
                }
                catch (exception &e)
                {
                    cerr << e.what() << '\n';
                }
            }
        fin.close();
        ifstream sin(stockFile);
        while (getline(sin, line))
            if (!line.empty())
            {
                try
                {
                    inv.loadUnit(BloodUnit::deserialize(line));
                }
                catch (exception &e)
                {
                    cerr << e.what() << '\n';
                }
            }
    }
    void save(const DonorRegistry &reg, const Inventory &inv)
    {
        ofstream fout(donorFile);
        if (!fout)
            throw runtime_error("Cannot open " + donorFile);
        for (const auto &d : reg.all())
            fout << d.serialize() << '\n';
        ofstream sout(stockFile);
        if (!sout)
            throw runtime_error("Cannot open " + stockFile);
        for (const auto &p : inv.getStock())
            for (const auto &u : p.second)
                sout << u.serialize() << '\n';
    }
    void log(const string &msg)
    {
        ofstream lout(logFile, ios::app); // append mode
        lout << Date::today().str() << "  " << msg << '\n';
    }
};

/* ---------- Template utility: safe validated input ---------- */
template <typename T>
T readValue(const string &prompt)
{
    T val;
    while (true)
    {
        cout << prompt;
        if (cin >> val)
        {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return val;
        }
        cout << "  Invalid input, try again.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}
string readLine(const string &prompt)
{
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

bool validGroup(const string &g)
{
    static const vector<string> groups = {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"};
    for (const auto &x : groups)
        if (x == g)
            return true;
    return false;
}

/* ---------------- Class 8 : BloodBankSystem (controller) ---------------- */
class BloodBankSystem
{
    DonorRegistry registry;
    Inventory inventory;
    FileManager files;
    Date today;

    void addDonor()
    {
        string n = readLine("  Name        : ");
        int a = readValue<int>("  Age         : ");
        string g = readValue<string>("  Blood group : ");
        if (!validGroup(g))
            throw invalid_argument("Unknown blood group " + g);
        if (a < 18 || a > 65)
            throw invalid_argument("Donor age must be 18-65");
        string p = readValue<string>("  Phone       : ");
        int id = registry.add(n, a, g, p);
        files.log("DONOR ADDED " + to_string(id) + " " + n);
        cout << "  >> Donor registered with ID " << id << '\n';
    }
    void listDonors(const vector<Donor> &v)
    {
        if (v.empty())
        {
            cout << "  No donors found.\n";
            return;
        }
        cout << left << setw(6) << "ID" << setw(18) << "Name" << setw(5) << "Age" << setw(6) << "Grp"
             << setw(13) << "Phone" << setw(12) << "LastDonated" << "Count\n"
             << string(65, '-') << '\n';
        for (const auto &d : v)
            d.display();
    }
    void searchDonor()
    {
        Donor *d = registry.find(readValue<int>("  Donor ID : "));
        if (!d)
        {
            cout << "  Donor not found.\n";
            return;
        }
        listDonors({*d});
        cout << "  Eligible to donate today: " << (d->isEligible(today) ? "YES" : "NO") << '\n';
    }
    void recordDonation()
    {
        Donor *d = registry.find(readValue<int>("  Donor ID : "));
        if (!d)
            throw runtime_error("Donor not found");
        if (!d->isEligible(today))
            throw runtime_error("Donor not eligible (90-day gap rule)");
        d->recordDonation(today);
        inventory.addUnit(d->getId(), d->getGroup(), today);
        files.log("DONATION by " + to_string(d->getId()) + " group " + d->getGroup());
        cout << "  >> 1 unit of " << d->getGroup() << " collected from " << *d
             << ". Expires " << today.addDays(BloodUnit::SHELF_LIFE).str() << '\n';
    }
    void issueBlood()
    {
        string g = readValue<string>("  Blood group required : ");
        if (!validGroup(g))
            throw invalid_argument("Unknown blood group " + g);
        int q = readValue<int>("  Units required       : ");
        if (q <= 0)
            throw invalid_argument("Quantity must be positive");
        string hosp = readLine("  Hospital / Patient   : ");
        inventory.removeExpired(today); // never issue expired blood
        vector<int> ids = inventory.issue(g, q);
        cout << "  >> Issued units:";
        for (int id : ids)
            cout << ' ' << id;
        cout << " to " << hosp << '\n';
        files.log("ISSUED " + to_string(q) + " x " + g + " to " + hosp);
    }

public:
    BloodBankSystem() : files("donors.txt", "inventory.txt", "transactions.log"), today(Date::today())
    {
        files.load(registry, inventory);
    }
    void run()
    {
        int ch;
        do
        {
            cout << "\n===== BLOOD BANK MANAGEMENT SYSTEM  (" << today.str() << ") =====\n"
                 << " 1. Register donor        2. View all donors\n"
                 << " 3. Search donor by ID    4. Donors by blood group\n"
                 << " 5. Record donation       6. Issue blood\n"
                 << " 7. Stock summary         8. View all units\n"
                 << " 9. Remove expired units 10. Delete donor\n"
                 << " 0. Save & Exit\n";
            ch = readValue<int>("Enter choice: ");
            try
            {
                switch (ch)
                {
                case 1:
                    addDonor();
                    break;
                case 2:
                    listDonors(registry.all());
                    break;
                case 3:
                    searchDonor();
                    break;
                case 4:
                {
                    string g = readValue<string>("  Blood group : ");
                    listDonors(registry.byGroup(g));
                    break;
                }
                case 5:
                    recordDonation();
                    break;
                case 6:
                    issueBlood();
                    break;
                case 7:
                    inventory.showSummary();
                    break;
                case 8:
                    inventory.showUnits();
                    break;
                case 9:
                {
                    int r = inventory.removeExpired(today);
                    files.log("EXPIRED REMOVED " + to_string(r));
                    cout << "  >> " << r << " expired unit(s) discarded.\n";
                    break;
                }
                case 10:
                {
                    int id = readValue<int>("  Donor ID : ");
                    cout << (registry.remove(id) ? "  >> Donor deleted.\n"
                                                 : "  Donor not found.\n");
                    break;
                }
                case 0:
                    files.save(registry, inventory);
                    cout << "  >> Data saved to files. Goodbye!\n";
                    break;
                default:
                    cout << "  Invalid choice.\n";
                }
            }
            catch (const exception &e)
            { // exception handling
                cout << "  ERROR: " << e.what() << '\n';
            }
        } while (ch != 0);
    }
};

int main()
{
    BloodBankSystem app;
    app.run();
    return 0;
}