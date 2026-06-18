#ifndef VENDINGMACHINE_H
#define VENDINGMACHINE_H

#include "Product.h"
#include "Member.h"
#include <vector>
#include <map>
#include <memory>
#include <string>

class VendingMachine {
private:
    std::vector<std::shared_ptr<Product>> products;
    std::map<int, int> coinInventory; // 面額 -> 數量 (50, 10, 5, 1)
    double currentBalance;            // 當前投入金額
    double machineEarnings;           // 販販機累積營收 (顧客實際消費的總額)
    
    // 會員管理
    std::map<std::string, Member> members;
    std::string activeMemberId;       // 當前登入的會員帳號，空字串代表未登入 (遊客)

    // 輔助函式：輔助解析 CSV 字串的雙引號或欄位
    std::vector<std::string> parseCsvLine(const std::string& line) const;

public:
    VendingMachine();

    // 檔案讀寫
    bool loadCatalog(const std::string& filename);
    bool saveCatalog(const std::string& filename) const;
    bool loadMembers(const std::string& filename);
    bool saveMembers(const std::string& filename) const;
    void logTransaction(const std::string& type, const std::string& details, double amount);

    // 交易管理
    void insertCoin(int coinValue);
    double getCurrentBalance() const { return currentBalance; }
    
    // 退幣功能 (取消交易)
    bool refundCoins(std::map<int, int>& returnedCoins);

    // 會員系統操作
    bool registerMember(const std::string& id, const std::string& name, const std::string& password);
    bool loginMember(const std::string& id, const std::string& password);
    void logoutMember();
    bool depositToActiveMember(); // 將目前投幣金額轉為儲值
    std::string getActiveMemberId() const { return activeMemberId; }
    bool getActiveMemberInfo(std::string& outName, double& outBalance) const;

    // 購買功能 (支援投幣支付或會員帳戶支付)
    bool purchaseProduct(const std::string& slotCode, bool useMemberBalance, std::map<int, int>& changeCoins, std::shared_ptr<Product>& dispensedProduct, std::string& errorMessage);

    // 管理者後台功能
    void removeExpiredProducts(std::vector<std::shared_ptr<Product>>& removedList);
    bool restockProduct(const std::string& slotCode, int quantity);
    bool changeProductPrice(const std::string& slotCode, double newPrice);
    double collectEarnings();
    double getMachineEarnings() const { return machineEarnings; }

    // 館藏與狀態查詢
    const std::vector<std::shared_ptr<Product>>& getProducts() const { return products; }
    const std::map<int, int>& getCoinInventory() const { return coinInventory; }
    void printSalesLog() const;
};

#endif // VENDINGMACHINE_H
