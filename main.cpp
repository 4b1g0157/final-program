#include "VendingMachine.h"
#include <iostream>
#include <iomanip>
#include <limits>
#include <string>
#include <algorithm>

// 安全的輸入輔助函式，防止輸入錯誤導致無窮迴圈
int getSafeInteger(const std::string& prompt) {
    int val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        } else {
            std::cout << "⚠️  輸入錯誤！請輸入有效的整數。\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}

double getSafeDouble(const std::string& prompt) {
    double val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        } else {
            std::cout << "⚠️  輸入錯誤！請輸入有效的數值。\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}

std::string getSafeString(const std::string& prompt) {
    std::string str;
    std::cout << prompt;
    std::cin >> str;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return str;
}

// 清除終端機畫面
void clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

// 輸出商品清單
void printCatalog(const VendingMachine& vm) {
    std::cout << "\n======================== 商品展示與貨架 ========================\n";
    
    // 飲料類
    std::cout << "\n🥤 [ 飲料區 (Beverage) ]\n";
    std::cout << "----------------------------------------------------------------\n";
    std::cout << "  槽位   商品名稱          售價    庫存   詳細規格\n";
    std::cout << "----------------------------------------------------------------\n";
    for (const auto& prod : vm.getProducts()) {
        if (prod->getProductType() == "Beverage") {
            std::cout << "   " << std::left << std::setw(6) << prod->getSlotCode()
                      << std::left << std::setw(18) << prod->getName()
                      << "$" << std::left << std::setw(7) << static_cast<int>(prod->getPrice())
                      << std::left << std::setw(7) << (prod->getStock() > 0 ? std::to_string(prod->getStock()) : "售罄")
                      << "(" << prod->getExtraProperty() << ")\n";
        }
    }

    // 零食類
    std::cout << "\n🍿 [ 零食區 (Snack) ]\n";
    std::cout << "----------------------------------------------------------------\n";
    std::cout << "  槽位   商品名稱          售價    庫存   詳細規格\n";
    std::cout << "----------------------------------------------------------------\n";
    for (const auto& prod : vm.getProducts()) {
        if (prod->getProductType() == "Snack") {
            std::cout << "   " << std::left << std::setw(6) << prod->getSlotCode()
                      << std::left << std::setw(18) << prod->getName()
                      << "$" << std::left << std::setw(7) << static_cast<int>(prod->getPrice())
                      << std::left << std::setw(7) << (prod->getStock() > 0 ? std::to_string(prod->getStock()) : "售罄")
                      << "(" << prod->getExtraProperty() << ")\n";
        }
    }

    // 鮮食類
    std::cout << "\n🍱 [ 鮮食區 (FreshFood) ]\n";
    std::cout << "----------------------------------------------------------------\n";
    std::cout << "  槽位   商品名稱          售價    庫存   有效期限\n";
    std::cout << "----------------------------------------------------------------\n";
    for (const auto& prod : vm.getProducts()) {
        if (prod->getProductType() == "FreshFood") {
            bool expired = prod->checkExpired();
            std::cout << "   " << std::left << std::setw(6) << prod->getSlotCode()
                      << std::left << std::setw(18) << prod->getName()
                      << "$" << std::left << std::setw(7) << static_cast<int>(prod->getPrice())
                      << std::left << std::setw(7) << (prod->getStock() > 0 ? std::to_string(prod->getStock()) : "售罄")
                      << prod->getExtraProperty();
            if (expired) {
                std::cout << " 🔴 [已過期]";
            }
            std::cout << "\n";
        }
    }
    std::cout << "================================================================\n";
}

// 管理者介面子迴圈
void runAdminMode(VendingMachine& vm) {
    std::string password = getSafeString("🔑 請輸入管理者密碼: ");
    if (password != "admin123") {
        std::cout << "❌ 密碼錯誤！無法進入管理員介面。\n";
        std::cout << "按 Enter 鍵返回...";
        std::cin.get();
        return;
    }

    while (true) {
        clearScreen();
        std::cout << "================================================\n";
        std::cout << "         🛠️  自動販賣機管理者後台系統           \n";
        std::cout << "================================================\n";
        std::cout << "[1] 一鍵下架所有過期鮮食\n";
        std::cout << "[2] 補充商品庫存\n";
        std::cout << "[3] 修改商品售價\n";
        std::cout << "[4] 提領機器累積營業額\n";
        std::cout << "[5] 檢視硬幣箱存量與營收\n";
        std::cout << "[6] 檢視銷售與交易日誌\n";
        std::cout << "[7] 返回顧客購買介面\n";
        std::cout << "------------------------------------------------\n";
        int choice = getSafeInteger("請選擇功能編號 [1-7]: ");

        if (choice == 7) {
            break;
        }

        switch (choice) {
            case 1: {
                std::vector<std::shared_ptr<Product>> removedList;
                vm.removeExpiredProducts(removedList);
                std::cout << "\n✅ 下架作業完成！\n";
                if (removedList.empty()) {
                    std::cout << "機器中目前沒有過期的鮮食。\n";
                } else {
                    std::cout << "共下架了 " << removedList.size() << " 件過期鮮食：\n";
                    for (const auto& prod : removedList) {
                        std::cout << " - [" << prod->getSlotCode() << "] " << prod->getName() << "\n";
                    }
                }
                break;
            }
            case 2: {
                printCatalog(vm);
                std::string slot = getSafeString("\n👉 請輸入要補貨的槽位代號 (如 A1): ");
                int qty = getSafeInteger("👉 請輸入要補貨的數量: ");
                if (vm.restockProduct(slot, qty)) {
                    std::cout << "✅ 補貨成功！\n";
                } else {
                    std::cout << "❌ 補貨失敗，無效的槽位代號。\n";
                }
                break;
            }
            case 3: {
                printCatalog(vm);
                std::string slot = getSafeString("\n👉 請輸入要修改價格的槽位代號 (如 A1): ");
                double price = getSafeDouble("👉 請輸入新的售價: ");
                if (vm.changeProductPrice(slot, price)) {
                    std::cout << "✅ 售價修改成功！\n";
                } else {
                    std::cout << "❌ 修改失敗，無效的槽位代號。\n";
                }
                break;
            }
            case 4: {
                double collected = vm.collectEarnings();
                std::cout << "\n💰 提領成功！本次提領金額：$" << collected << " 元。\n";
                std::cout << "當前機器剩餘營業額餘額：$" << vm.getMachineEarnings() << " 元。\n";
                break;
            }
            case 5: {
                std::cout << "\n💵 【硬幣箱存量一覽】\n";
                std::cout << "--------------------------------\n";
                for (const auto& pair : vm.getCoinInventory()) {
                    std::cout << "  - 面額 " << std::setw(2) << pair.first 
                              << " 元：剩餘 " << std::setw(3) << pair.second << " 個硬幣\n";
                }
                std::cout << "--------------------------------\n";
                std::cout << "當前機器內累積營收 (未提領)：$" << vm.getMachineEarnings() << " 元\n";
                break;
            }
            case 6: {
                vm.printSalesLog();
                break;
            }
            default:
                std::cout << "⚠️  無效的選項，請重新選擇。\n";
        }
        std::cout << "\n按 Enter 鍵繼續...";
        std::cin.get();
    }
}

void runMemberMenu(VendingMachine& vm) {
    while (true) {
        clearScreen();
        std::cout << "================================================================\n";
        std::cout << "                     👤 會員功能系統選單                        \n";
        std::cout << "================================================================\n";
        
        std::string mName;
        double mBalance;
        if (vm.getActiveMemberInfo(mName, mBalance)) {
            std::cout << "  當前登入會員：" << vm.getActiveMemberId() << " - " << mName << "\n";
            std::cout << "  會員帳戶餘額：$" << static_cast<int>(mBalance) << " 元\n";
        } else {
            std::cout << "  當前狀態：遊客模式 (未登入)\n";
        }
        std::cout << "  當前投幣餘額：$" << static_cast<int>(vm.getCurrentBalance()) << " 元\n";
        std::cout << "----------------------------------------------------------------\n";
        std::cout << "  [1] 註冊新會員\n";
        std::cout << "  [2] 登入會員帳號\n";
        std::cout << "  [3] 將投幣餘額存入會員帳戶 (儲值)\n";
        std::cout << "  [4] 會員帳號登出\n";
        std::cout << "  [5] 返回自動販賣機主畫面\n";
        std::cout << "================================================================\n";
        int choice = getSafeInteger("請選擇功能編號 [1-5]: ");

        if (choice == 5) {
            break;
        }

        switch (choice) {
            case 1: {
                std::string id = getSafeString("👉 請輸入欲註冊的會員帳號 (如 M003): ");
                std::string name = getSafeString("👉 請輸入會員姓名 (如 Charlie): ");
                if (vm.registerMember(id, name)) {
                    std::cout << "✅ 註冊成功！歡迎加入會員。您的帳號為: " << id << "\n";
                } else {
                    std::cout << "❌ 註冊失敗！此帳號可能已被使用或輸入有誤。\n";
                }
                break;
            }
            case 2: {
                std::string id = getSafeString("👉 請輸入登入帳號: ");
                if (vm.loginMember(id)) {
                    std::cout << "✅ 登入成功！\n";
                } else {
                    std::cout << "❌ 登入失敗！找不到該會員帳號。\n";
                }
                break;
            }
            case 3: {
                if (vm.getActiveMemberId().empty()) {
                    std::cout << "❌ 儲值失敗：您必須先登入會員！\n";
                } else if (vm.getCurrentBalance() <= 0) {
                    std::cout << "❌ 儲值失敗：請先投幣！當前投幣餘額為 $0 元。\n";
                } else {
                    double depAmount = vm.getCurrentBalance();
                    if (vm.depositToActiveMember()) {
                        std::cout << "✅ 儲值成功！已將當前投幣 $" << depAmount << " 元存入會員帳戶。\n";
                    } else {
                        std::cout << "❌ 儲值失敗。\n";
                    }
                }
                break;
            }
            case 4: {
                vm.logoutMember();
                std::cout << "✅ 已成功登出會員帳號。\n";
                break;
            }
            default:
                std::cout << "⚠️  無效的選項，請重新選擇。\n";
        }
        std::cout << "\n按 Enter 鍵繼續...";
        std::cin.get();
    }
}

int main() {
    // 設定終端機支援 UTF-8 (部分 Windows 系統需要)
#ifdef _WIN32
    std::system("chcp 65001 > nul");
#endif

    VendingMachine vm;
    if (!vm.loadCatalog("vending_layout.csv")) {
        std::cerr << "❌ 錯誤：無法載入 vending_layout.csv。請確認檔案是否存在！\n";
        return 1;
    }
    
    // 載入會員資料庫
    vm.loadMembers("members.csv");

    while (true) {
        clearScreen();
        std::cout << "================================================================\n";
        std::cout << "               🏪  智慧自動販賣機 & 庫存系統  🏪                \n";
        std::cout << "================================================================\n";
        
        std::string mName;
        double mBalance;
        if (vm.getActiveMemberInfo(mName, mBalance)) {
            std::cout << " 👤 當前會員：" << vm.getActiveMemberId() << " - " << mName 
                      << " | 帳戶餘額：$" << static_cast<int>(mBalance) << " 元\n";
        } else {
            std::cout << " 👤 當前會員：[遊客模式]\n";
        }
        std::cout << " 當前投幣餘額：$" << static_cast<int>(vm.getCurrentBalance()) << " 元\n";
        
        printCatalog(vm);

        std::cout << "【顧客模式】請選擇操作：\n";
        std::cout << " [1] 投入硬幣 (接受 50, 10, 5, 1 元)\n";
        std::cout << " [2] 選擇商品購買\n";
        std::cout << " [3] 退幣並結束交易\n";
        std::cout << " [4] 會員系統功能選單\n";
        std::cout << " [5] 進入管理者後台系統\n";
        std::cout << " [0] 關閉系統\n";
        std::cout << "----------------------------------------------------------------\n";
        int choice = getSafeInteger("請選擇操作項目 [0-5]: ");

        if (choice == 0) {
            // 自動儲存後退出
            vm.saveCatalog("vending_layout.csv");
            vm.saveMembers("members.csv");
            std::cout << "\n感謝您的使用！系統關閉中...\n";
            break;
        }

        switch (choice) {
            case 1: {
                int coin = getSafeInteger("請投入硬幣金額 (50, 10, 5, 1)：");
                if (coin == 50 || coin == 10 || coin == 5 || coin == 1) {
                    vm.insertCoin(coin);
                    std::cout << "✅ 成功投入 $" << coin << " 元。\n";
                } else {
                    std::cout << "❌ 本機器只支援面額 50, 10, 5, 1 元的硬幣！\n";
                }
                break;
            }
            case 2: {
                std::string slot = getSafeString("請輸入欲購買的商品槽位編號 (例如 A1): ");
                // 將輸入轉為大寫，提高容錯性
                std::transform(slot.begin(), slot.end(), slot.begin(), ::toupper);
                
                bool useMemberBalance = false;
                if (!vm.getActiveMemberId().empty()) {
                    std::cout << "\n💰 偵測到會員登入，請選擇付款方式：\n";
                    std::cout << " [1] 投幣餘額付款\n";
                    std::cout << " [2] 會員帳戶餘額付款\n";
                    int payChoice = getSafeInteger("請選擇 [1-2]: ");
                    if (payChoice == 2) {
                        useMemberBalance = true;
                    }
                }

                std::map<int, int> changeCoins;
                std::shared_ptr<Product> dispensed = nullptr;
                std::string errorMsg;

                if (vm.purchaseProduct(slot, useMemberBalance, changeCoins, dispensed, errorMsg)) {
                    // 購買成功
                    dispensed->dispense();
                    
                    if (useMemberBalance) {
                        std::string memberName;
                        double memberBal;
                        vm.getActiveMemberInfo(memberName, memberBal);
                        std::cout << "💵 已從您的會員帳戶扣除 $" << static_cast<int>(dispensed->getPrice()) << " 元。\n";
                        std::cout << "👤 帳戶剩餘餘額：$" << static_cast<int>(memberBal) << " 元。\n";
                    } else {
                        // 顯示找零
                        if (!changeCoins.empty()) {
                            std::cout << "💵 找零清單：\n";
                            int totalChange = 0;
                            for (const auto& pair : changeCoins) {
                                std::cout << "  - 面額 " << pair.first << " 元： " << pair.second << " 個\n";
                                totalChange += pair.first * pair.second;
                            }
                            std::cout << "共找您 $" << totalChange << " 元。\n";
                        } else {
                            std::cout << "💵 無需找零，謝謝您的購買！\n";
                        }
                    }
                } else {
                    std::cout << "❌ 交易失敗：" << errorMsg << "\n";
                }
                break;
            }
            case 3: {
                std::map<int, int> refunded;
                double balanceBefore = vm.getCurrentBalance();
                if (vm.refundCoins(refunded)) {
                    std::cout << "💵 已退回您的餘額：$" << balanceBefore << " 元。\n";
                    std::cout << "退回硬幣明細：\n";
                    for (const auto& pair : refunded) {
                        std::cout << "  - 面額 " << pair.first << " 元： " << pair.second << " 個\n";
                    }
                } else {
                    std::cout << "當前餘額為 $0 元，無須退幣。\n";
                }
                break;
            }
            case 4: {
                runMemberMenu(vm);
                break;
            }
            case 5: {
                runAdminMode(vm);
                break;
            }
            default:
                std::cout << "⚠️  無效的選項，請重新輸入。\n";
        }
        std::cout << "\n按 Enter 鍵繼續...";
        std::cin.get();
    }

    return 0;
}
