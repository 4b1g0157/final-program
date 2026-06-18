#ifndef MEMBER_H
#define MEMBER_H

#include <string>

class Member {
private:
    std::string memberId;
    std::string name;
    double balance;
    std::string password; // 會員登入密碼

public:
    // 預設建構子，STL map 容器需要
    Member() : memberId(""), name(""), balance(0.0), password("") {}

    Member(const std::string& id, const std::string& name, double balance = 0.0, const std::string& password = "")
        : memberId(id), name(name), balance(balance), password(password) {}

    // Getters
    std::string getId() const { return memberId; }
    std::string getName() const { return name; }
    double getBalance() const { return balance; }
    std::string getPassword() const { return password; }

    // 密碼驗證
    bool checkPassword(const std::string& input) const {
        return password == input;
    }

    // 餘額操作
    void addBalance(double amount) {
        if (amount > 0) {
            balance += amount;
        }
    }

    bool deductBalance(double amount) {
        if (amount > 0 && balance >= amount) {
            balance -= amount;
            return true;
        }
        return false;
    }
};

#endif // MEMBER_H
