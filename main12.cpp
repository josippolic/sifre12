#include <iostream>
#include <fstream>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <random>
#include <ctime>
#include <cmath>
#include <limits>
#include <algorithm>

using namespace std;

// Konstante
const string LOG_FILE = "passwords5.txt";
const string COUNT_FILE = "password_counts.txt";
const string JOHN_LIST_PATH = "/home/korisnik/usr/share/wordlists/john.lst";
const string WIFITE_LIST_PATH = "/home/korisnik/usr/share/wordlists/wifite.txt";
const string ROCKYOU_LIST_PATH = "/home/korisnik/usr/share/wordlists/rockyou.txt";
const string CHARACTERS = "abcdefghijklmnopqrstuvwxyz0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ@Ł!&#$/<>*ł?£&{}[]€;:-_÷^";

// Pomoćna funkcija za provjeru snage lozinke
bool isStrong(const string& pass) {
    bool hasUpper = false, hasLower = false, hasDigit = false, hasSpecial = false;
    string specialChars = "@Ł!&#$/<>*ł?£&{}[]€;:-_÷^";

    for (char c : pass) {
        if (isupper(c)) hasUpper = true;
        else if (islower(c)) hasLower = true;
        else if (isdigit(c)) hasDigit = true;
        else if (specialChars.find(c) != string::npos) hasSpecial = true;
    }
    return hasUpper && hasLower && hasDigit && hasSpecial;
}

// Sigurniji generator slučajnih brojeva s provjerom kompleksnosti
string generatePassword(int length, bool forceStrong = true) {
    static random_device rd;
    static mt19937 gen(rd());
    static uniform_int_distribution<> dis(0, CHARACTERS.length() - 1);

    string password;
    int attempts = 0;

    do {
        password = "";
        for (int i = 0; i < length; ++i) {
            password += CHARACTERS[dis(gen)];
        }
        attempts++;
        // Ako ne tražimo jaku lozinku ili je već jaka, izađi. 
        // Limit od 1000 pokušaja sprječava beskonačnu petlju.
    } while (forceStrong && !isStrong(password) && attempts < 1000);

    return password;
}

unordered_map<string, int> readPasswords() {
    unordered_map<string, int> passwords;
    ifstream file(COUNT_FILE);
    string password;
    int count;
    while (file >> password >> count) {
        passwords[password] = count;
    }
    return passwords;
}

void writePasswords(const unordered_map<string, int>& passwords) {
    ofstream file(COUNT_FILE);
    for (const auto& entry : passwords) {
        file << entry.first << " " << entry.second << "\n";
    }
}

unordered_set<string> readWordlist(const string& path) {
    unordered_set<string> blacklist;
    ifstream file(path);
    if (!file.is_open()) {
        cout << "⚠️ Upozorenje: Datoteka nije pronađena: " << path << endl;
        return blacklist;
    }
    string word;
    while (getline(file, word)) {
        if (!word.empty()) blacklist.insert(word);
    }
    return blacklist;
}

double calculateEntropy(int length, int charsetSize) {
    return length * log2(charsetSize);
}

string getCurrentTimestamp() {
    time_t now = time(0);
    tm* ltm = localtime(&now);
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%d.%m.%Y %H:%M", ltm);
    return string(buffer);
}

int safeInputInt(const string& prompt, int min, int max) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;
        if (cin.fail() || value < min || value > max) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "❌ Neispravan unos. Pokušaj ponovno (raspon " << min << "-" << max << ").\n";
        } else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
    }
}

void passwordGenerator() {
    unordered_map<string, int> passwords = readPasswords();
    unordered_set<string> blacklist;

    cout << "\n================== Password Generator App ==================\n\n";
    cout << "Odaberi wordlist:\n";
    cout << "1. john.lst\n";
    cout << "2. wifite.txt\n";
    cout << "3. rockyou.txt\n";
    cout << "4. svi (john + wifite + rockyou)\n";
    cout << "5. Bez wordliste (samo generiraj)\n";
    int choice = safeInputInt("Tvoj izbor (1-5): ", 1, 5);

    if (choice == 1) blacklist = readWordlist(JOHN_LIST_PATH);
    else if (choice == 2) blacklist = readWordlist(WIFITE_LIST_PATH);
    else if (choice == 3) blacklist = readWordlist(ROCKYOU_LIST_PATH);
    else if (choice == 4) {
        blacklist = readWordlist(JOHN_LIST_PATH);
        unordered_set<string> wifite = readWordlist(WIFITE_LIST_PATH);
        unordered_set<string> rockyou = readWordlist(ROCKYOU_LIST_PATH);
        blacklist.insert(wifite.begin(), wifite.end());
        blacklist.insert(rockyou.begin(), rockyou.end());
    }

    cout << "\nOdaberi opciju:\n";
    cout << "1. Ručno generiraj lozinku\n";
    cout << "2. Automatski generiraj (izbjegni wordlistu)\n";
    cout << "3. Potpuno unikatna lozinka (duža)\n";
    int option = safeInputInt("Unesi broj: ", 1, 3);

    string password;
    int passlen;

    if (option == 1 || option == 2) {
        passlen = safeInputInt("Unesi dužinu lozinke (8-15): ", 8, 15);
        do {
            password = generatePassword(passlen, true);
        } while (blacklist.find(password) != blacklist.end());
    } else if (option == 3) {
        static random_device rd;
        static mt19937 gen(rd());
        uniform_int_distribution<> lenDist(12, 20); // Duže lozinke za veću unikatnost
        do {
            passlen = lenDist(gen);
            password = generatePassword(passlen, true);
        } while (passwords.find(password) != passwords.end() || blacklist.find(password) != blacklist.end());
    }

    double entropy = calculateEntropy(passlen, CHARACTERS.length());
    string timestamp = getCurrentTimestamp();
    passwords[password]++;

    cout << "\n🔐 Lozinka: " << password;
    cout << "\n📊 Entropija: " << (int)entropy << " bita";
    cout << "\n🔁 Generirana " << passwords[password] << " puta.";
    cout << "\n⚠️  Blacklist status: PROLAZ\n";

    ofstream log(LOG_FILE, ios::app);
    if (log.is_open()) {
        log << "---------------------------\n";
        log << "Datum: " << timestamp << "\n";
        log << "Lozinka: " << password << "\n";
        log << "Entropija: " << entropy << " bita\n";
        log << "Broj generiranja: " << passwords[password] << "\n";
        log << "Blacklist status: PROLAZ\n";
        log << "---------------------------\n";
        log.close();
    }

    writePasswords(passwords);
}

int main() {
    passwordGenerator();
    return 0;
}
