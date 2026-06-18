#include "VendingMachine.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <ctime>
#include <chrono>
#include <iomanip>

// 取得目前系統日期時間的字串
static std::string getCurrentDateTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t nowTimeT = std::chrono::system_clock::to_time_t(now);
    std::tm* tmPtr = std::localtime(&nowTimeT);
    if (!tmPtr) return "Unknown Time";
    std::ostringstream oss;
    oss << std::put_time(tmPtr, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

// 輔助函式：用來分割自訂格式的 ExtraProperty
static std::vector<std::string> splitString(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

VendingMachine::VendingMachine() {
    currentBalance = 0.0;
    machineEarnings = 0.0;
    
    // 初始化販賣機的零錢預備金 (面額 -> 數量)
    coinInventory[50] = 10;
    coinInventory[10] = 20;
    coinInventory[5] = 30;
    coinInventory[1] = 50;
}

// 自訂 CSV 欄位解析器
std::vector<std::string> VendingMachine::parseCsvLine(const std::string& line) const {
    std::vector<std::string> result;
    std::string currentField;
    bool inQuotes = false;
    for (size_t i = 0; i < line.length(); ++i) {
        char c = line[i];
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == ',' && !inQuotes) {
            result.push_back(currentField);
            currentField.clear();
        } else {
            currentField += c;
        }
    }
    result.push_back(currentField);
    return result;
}

// 讀取設定檔 (CSV)
bool VendingMachine::loadCatalog(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    products.clear();
    std::string line;
    // 讀取標頭列 (Type,SlotCode,Name,Price,Stock,ExtraProperty)
    if (std::getline(file, line)) {
        // 忽略標頭列
    }

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::vector<std::string> fields = parseCsvLine(line);
        if (fields.size() < 6) continue;

        std::string type = fields[0];
        std::string slotCode = fields[1];
        std::string name = fields[2];
        double price = std::stod(fields[3]);
        int stock = std::stoi(fields[4]);
        std::string extra = fields[5];

        if (type == "Beverage") {
            // 解析 ExtraProperty: 例如 "350ml_Cold" 或 "250ml_Hot"
            std::vector<std::string> parts = splitString(extra, '_');
            int volume = 350;
            bool isHot = false;
            if (parts.size() >= 1) {
                // 移除非數字字元取得容量
                std::string volStr;
                for (char c : parts[0]) {
                    if (std::isdigit(c)) volStr += c;
                }
                if (!volStr.empty()) volume = std::stoi(volStr);
            }
            if (parts.size() >= 2) {
                isHot = (parts[1] == "Hot");
            }
            products.push_back(std::make_shared<Beverage>(name, price, stock, slotCode, volume, isHot));
        }
        else if (type == "Snack") {
            // 解析 ExtraProperty: 例如 "60g_Allergen" 或 "60g_NoAllergen"
            std::vector<std::string> parts = splitString(extra, '_');
            int weight = 60;
            bool hasAllergens = false;
            if (parts.size() >= 1) {
                std::string wtStr;
                for (char c : parts[0]) {
                    if (std::isdigit(c)) wtStr += c;
                }
                if (!wtStr.empty()) weight = std::stoi(wtStr);
            }
            if (parts.size() >= 2) {
                hasAllergens = (parts[1] == "Allergen");
            }
            products.push_back(std::make_shared<Snack>(name, price, stock, slotCode, weight, hasAllergens));
        }
        else if (type == "FreshFood") {
            // 鮮食的 ExtraProperty 直接就是過期時間字串
            products.push_back(std::make_shared<FreshFood>(name, price, stock, slotCode, extra));
        }
    }
    file.close();
    return true;
}

// 寫回設定檔 (CSV)
bool VendingMachine::saveCatalog(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << "Type,SlotCode,Name,Price,Stock,ExtraProperty\n";
    for (const auto& prod : products) {
        file << prod->getProductType() << ","
             << prod->getSlotCode() << ","
             << prod->getName() << ","
             << prod->getPrice() << ","
             << prod->getStock() << ","
             << prod->getExtraProperty() << "\n";
    }
    file.close();
    return true;
}

// 寫入交易日誌 (Log)
void VendingMachine::logTransaction(const std::string& type, const std::string& details, double amount) {
    std::ofstream logFile("sales_log.txt", std::ios::app);
    if (logFile.is_open()) {
        logFile << "[" << getCurrentDateTime() << "] "
                << "[" << type << "] "
                << details << " | 金額: $" << amount << "\n";
        logFile.close();
    }
}

// 顧客投入硬幣
void VendingMachine::insertCoin(int coinValue) {
    if (coinValue == 50 || coinValue == 10 || coinValue == 5 || coinValue == 1) {
        coinInventory[coinValue]++;
        currentBalance += coinValue;
        logTransaction("COIN_IN", "投入硬幣 面額 " + std::to_string(coinValue) + " 元", coinValue);
    }
}

// 貪婪找零輔助函式
static bool calculateChangeHelper(int changeAmount, const std::map<int, int>& availableCoins, std::map<int, int>& changeResult) {
    int remaining = changeAmount;
    int faceValues[] = {50, 10, 5, 1};
    for (int val : faceValues) {
        int countNeeded = remaining / val;
        auto it = availableCoins.find(val);
        int countAvailable = (it != availableCoins.end()) ? it->second : 0;
        int countToUse = std::min(countNeeded, countAvailable);
        if (countToUse > 0) {
            changeResult[val] = countToUse;
            remaining -= countToUse * val;
        }
    }
    return remaining == 0;
}

// 退幣功能 (取消交易)
bool VendingMachine::refundCoins(std::map<int, int>& returnedCoins) {
    if (currentBalance <= 0) {
        return false;
    }

    int balanceInt = static_cast<int>(currentBalance);
    std::map<int, int> changeResult;
    // 使用貪婪法從零錢箱計算退幣組合
    if (calculateChangeHelper(balanceInt, coinInventory, changeResult)) {
        for (const auto& pair : changeResult) {
            coinInventory[pair.first] -= pair.second;
        }
        returnedCoins = changeResult;
        logTransaction("REFUND", "顧客取消交易退幣", currentBalance);
        currentBalance = 0.0;
        return true;
    } else {
        // 如果零錢箱無法湊出精確退幣金額 (極罕見，因為剛投進去的錢就在箱子裡)
        // 則盡量退，最後強制歸零
        logTransaction("REFUND_ERR", "退幣時零錢箱餘額分配失敗，強制退回部分硬幣", currentBalance);
        currentBalance = 0.0;
        return false;
    }
}

// 購買商品
bool VendingMachine::purchaseProduct(const std::string& slotCode, bool useMemberBalance, std::map<int, int>& changeCoins, std::shared_ptr<Product>& dispensedProduct, std::string& errorMessage) {
    // 尋找商品
    std::shared_ptr<Product> targetProduct = nullptr;
    for (const auto& prod : products) {
        if (prod->getSlotCode() == slotCode) {
            targetProduct = prod;
            break;
        }
    }

    if (!targetProduct) {
        errorMessage = "找不到該槽位編號的商品！";
        return false;
    }

    if (targetProduct->getStock() <= 0) {
        errorMessage = "該商品已售罄！";
        return false;
    }

    if (targetProduct->checkExpired()) {
        errorMessage = "此鮮食商品已過期，為了安全已無法購買！";
        return false;
    }

    if (useMemberBalance) {
        if (activeMemberId.empty()) {
            errorMessage = "您尚未登入會員，無法使用帳戶餘額扣款！";
            return false;
        }
        
        auto it = members.find(activeMemberId);
        if (it == members.end()) {
            errorMessage = "查無此會員帳號！";
            return false;
        }

        Member& member = it->second;
        if (member.getBalance() < targetProduct->getPrice()) {
            errorMessage = "會員帳戶餘額不足，請先儲值或選擇其他付款方式！";
            return false;
        }

        // 扣款與出貨
        member.deductBalance(targetProduct->getPrice());
        targetProduct->setStock(targetProduct->getStock() - 1);
        machineEarnings += targetProduct->getPrice();
        dispensedProduct = targetProduct;

        logTransaction("MEMBER_BUY", "會員 " + activeMemberId + " 餘額購買: " + targetProduct->getName() + " (" + slotCode + ")", targetProduct->getPrice());
        
        saveCatalog("vending_layout.csv");
        saveMembers("members.csv");
        return true;

    } else {
        // 投幣餘額扣款
        if (currentBalance < targetProduct->getPrice()) {
            errorMessage = "餘額不足，請繼續投幣！";
            return false;
        }

        int priceInt = static_cast<int>(targetProduct->getPrice());
        int balanceInt = static_cast<int>(currentBalance);
        int changeNeeded = balanceInt - priceInt;

        std::map<int, int> changeResult;
        // 計算找零組合
        if (changeNeeded > 0 && !calculateChangeHelper(changeNeeded, coinInventory, changeResult)) {
            errorMessage = "機內零錢儲備不足以找零，交易取消。請退幣或選擇其他商品！";
            return false;
        }

        // 成功交易，套用變更
        if (changeNeeded > 0) {
            for (const auto& pair : changeResult) {
                coinInventory[pair.first] -= pair.second;
            }
            changeCoins = changeResult;
        }

        targetProduct->setStock(targetProduct->getStock() - 1);
        machineEarnings += targetProduct->getPrice();
        dispensedProduct = targetProduct;

        logTransaction("PURCHASE", "購買商品: " + targetProduct->getName() + " (" + slotCode + ")", targetProduct->getPrice());
        if (changeNeeded > 0) {
            logTransaction("CHANGE", "找零金額: " + std::to_string(changeNeeded) + " 元", changeNeeded);
        }

        currentBalance = 0.0; // 交易完成，投幣餘額歸零
        saveCatalog("vending_layout.csv"); // 自動存檔保存最新庫存
        return true;
    }
}

// 管理者一鍵下架過期鮮食
void VendingMachine::removeExpiredProducts(std::vector<std::shared_ptr<Product>>& removedList) {
    // 分割已過期與未過期的商品
    // 使用 std::stable_partition 或 std::partition
    auto it = std::stable_partition(products.begin(), products.end(), [](const std::shared_ptr<Product>& prod) {
        return !prod->checkExpired();
    });

    // 蒐集過期下架的商品
    for (auto tempIt = it; tempIt != products.end(); ++tempIt) {
        removedList.push_back(*tempIt);
        logTransaction("ADMIN_EXPIRED", "自動下架過期商品: " + (*tempIt)->getName() + " (" + (*tempIt)->getSlotCode() + ")", 0.0);
    }

    // 刪除過期商品
    products.erase(it, products.end());
    saveCatalog("vending_layout.csv"); // 儲存變更
}

// 管理者補貨
bool VendingMachine::restockProduct(const std::string& slotCode, int quantity) {
    if (quantity <= 0) return false;
    for (auto& prod : products) {
        if (prod->getSlotCode() == slotCode) {
            prod->addStock(quantity);
            logTransaction("ADMIN_RESTOCK", "商品補貨: " + prod->getName() + " (" + slotCode + ") 數量: +" + std::to_string(quantity), 0.0);
            saveCatalog("vending_layout.csv");
            return true;
        }
    }
    return false;
}

// 管理者調整售價
bool VendingMachine::changeProductPrice(const std::string& slotCode, double newPrice) {
    if (newPrice < 0) return false;
    for (auto& prod : products) {
        if (prod->getSlotCode() == slotCode) {
            double oldPrice = prod->getPrice();
            prod->setPrice(newPrice);
            logTransaction("ADMIN_PRICE", "價格調整: " + prod->getName() + " (" + slotCode + ") 價格: $" + std::to_string(oldPrice) + " -> $" + std::to_string(newPrice), newPrice);
            saveCatalog("vending_layout.csv");
            return true;
        }
    }
    return false;
}

// 管理者提領累積收益
double VendingMachine::collectEarnings() {
    double temp = machineEarnings;
    if (temp > 0) {
        machineEarnings = 0.0;
        logTransaction("ADMIN_COLLECT", "管理者提取營收", temp);
    }
    return temp;
}

// 讀取並列印交易日誌到控制台
void VendingMachine::printSalesLog() const {
    std::ifstream logFile("sales_log.txt");
    if (!logFile.is_open()) {
        std::cout << "目前無任何銷售日誌紀錄。\n";
        return;
    }
    std::string line;
    std::cout << "\n================ 銷售日誌紀錄 ================\n";
    while (std::getline(logFile, line)) {
        std::cout << line << "\n";
    }
    std::cout << "=============================================\n";
    logFile.close();
}

// === 以下為會員系統實作 ===

// 載入會員資料 (CSV)
bool VendingMachine::loadMembers(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        // 如果檔案不存在，代表為第一次執行，直接回傳 true
        return true;
    }

    members.clear();
    std::string line;
    // 讀取標頭列
    if (std::getline(file, line)) {
        // 忽略標頭列
    }

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::vector<std::string> fields = parseCsvLine(line);
        if (fields.size() < 3) continue;

        std::string id = fields[0];
        std::string name = fields[1];
        double balance = std::stod(fields[2]);
        std::string pw = (fields.size() >= 4) ? fields[3] : "";

        members[id] = Member(id, name, balance, pw);
    }
    file.close();
    return true;
}

// 儲存會員資料 (CSV)
bool VendingMachine::saveMembers(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << "MemberId,Name,Balance,Password\n";
    for (const auto& pair : members) {
        file << pair.second.getId() << ","
             << pair.second.getName() << ","
             << pair.second.getBalance() << ","
             << pair.second.getPassword() << "\n";
    }
    file.close();
    return true;
}

// 註冊會員
bool VendingMachine::registerMember(const std::string& id, const std::string& name, const std::string& password) {
    if (id.empty() || name.empty() || password.empty()) return false;
    if (members.find(id) != members.end()) {
        return false; // 已存在相同的會員帳號
    }
    members[id] = Member(id, name, 0.0, password);
    logTransaction("MEMBER_REG", "註冊新會員: " + name + " (ID: " + id + ")", 0.0);
    saveMembers("members.csv");
    return true;
}

// 登入會員
bool VendingMachine::loginMember(const std::string& id, const std::string& password) {
    auto it = members.find(id);
    if (it != members.end() && it->second.checkPassword(password)) {
        activeMemberId = id;
        logTransaction("MEMBER_LOGIN", "會員登入 ID: " + id, 0.0);
        return true;
    }
    return false;
}

// 登出會員
void VendingMachine::logoutMember() {
    if (!activeMemberId.empty()) {
        logTransaction("MEMBER_LOGOUT", "會員登出 ID: " + activeMemberId, 0.0);
        activeMemberId = "";
    }
}

// 儲值 (將投幣餘額轉入目前登入會員)
bool VendingMachine::depositToActiveMember() {
    if (activeMemberId.empty() || currentBalance <= 0) {
        return false;
    }
    auto it = members.find(activeMemberId);
    if (it != members.end()) {
        double depositAmount = currentBalance;
        it->second.addBalance(depositAmount);
        currentBalance = 0.0; // 投幣餘額歸零
        
        logTransaction("MEMBER_DEPOSIT", "會員 " + activeMemberId + " 儲值: " + std::to_string(depositAmount) + " 元", depositAmount);
        saveMembers("members.csv");
        return true;
    }
    return false;
}

// 獲取當前登入會員資訊
bool VendingMachine::getActiveMemberInfo(std::string& outName, double& outBalance) const {
    if (activeMemberId.empty()) {
        return false;
    }
    auto it = members.find(activeMemberId);
    if (it != members.end()) {
        outName = it->second.getName();
        outBalance = it->second.getBalance();
        return true;
    }
    return false;
}
