#include "Product.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <chrono>

// === Product Base Implementation ===
Product::Product(const std::string& name, double price, int stock, const std::string& slotCode)
    : name(name), price(price), stock(stock), slotCode(slotCode) {}


// === Beverage Implementation ===
Beverage::Beverage(const std::string& name, double price, int stock, const std::string& slotCode, int volume, bool isHot)
    : Product(name, price, stock, slotCode), volume(volume), isHot(isHot) {}

void Beverage::dispense() const {
    std::cout << "\n>>> [咚嚨！] 一瓶 " << volume << "ml 的 " << name;
    if (isHot) {
        std::cout << " (熱) 已掉落到出貨口，請小心燙手！\n";
    } else {
        std::cout << " (冰) 已掉落到出貨口，請盡情享用！\n";
    }
}

std::string Beverage::getExtraProperty() const {
    // 格式：容量ml_熱/冷
    return std::to_string(volume) + "ml_" + (isHot ? "Hot" : "Cold");
}


// === Snack Implementation ===
Snack::Snack(const std::string& name, double price, int stock, const std::string& slotCode, int weight, bool hasAllergens)
    : Product(name, price, stock, slotCode), weight(weight), hasAllergens(hasAllergens) {}

void Snack::dispense() const {
    std::cout << "\n>>> [唰啦！] 一包 " << weight << "g 的 " << name << " 已掉落到出貨口！\n";
    if (hasAllergens) {
        std::cout << "⚠️  提示：本商品含有過敏原，請在食用前確認過敏原標示。\n";
    }
}

std::string Snack::getExtraProperty() const {
    // 格式：重量g_過敏原狀態
    return std::to_string(weight) + "g_" + (hasAllergens ? "Allergen" : "NoAllergen");
}


// === FreshFood Implementation ===
FreshFood::FreshFood(const std::string& name, double price, int stock, const std::string& slotCode, const std::string& expiryTime)
    : Product(name, price, stock, slotCode), expiryTime(expiryTime) {}

void FreshFood::dispense() const {
    std::cout << "\n>>> [叮！] " << name << " 已成功出貨！\n";
    std::cout << "📢  提示：本商品為鮮食，有效期限至：" << expiryTime << "，請儘速食用或微波加熱！\n";
}

bool FreshFood::checkExpired() const {
    // 解析到期時間字串 "YYYY-MM-DD HH:MM"
    std::tm expiryTm = {};
    std::istringstream ss(expiryTime);
    ss >> std::get_time(&expiryTm, "%Y-%m-%d %H:%M");
    if (ss.fail()) {
        // 若格式錯誤，預設不過期，避免誤判
        return false;
    }
    
    // 設定 tm_isdst 為 -1 讓系統自動判定日光節約時間
    expiryTm.tm_isdst = -1;
    std::time_t expiryTimeT = std::mktime(&expiryTm);
    if (expiryTimeT == -1) {
        return false;
    }

    // 取得當前系統時間
    auto now = std::chrono::system_clock::now();
    std::time_t nowTimeT = std::chrono::system_clock::to_time_t(now);

    // 比較兩者：如果到期時間比當前時間早，代表已過期
    return difftime(expiryTimeT, nowTimeT) < 0;
}
