#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>

// 商品基底類別 (Abstract Base Class)
class Product {
protected:
    std::string name;
    double price;
    int stock;
    std::string slotCode;

public:
    Product(const std::string& name, double price, int stock, const std::string& slotCode);
    virtual ~Product() = default;

    // Getters
    std::string getName() const { return name; }
    double getPrice() const { return price; }
    int getStock() const { return stock; }
    std::string getSlotCode() const { return slotCode; }

    // Setters
    void setPrice(double newPrice) { price = newPrice; }
    void setStock(int newStock) { stock = newStock; }
    void addStock(int quantity) { stock += quantity; }

    // 多型虛擬函式
    virtual void dispense() const = 0;
    virtual bool checkExpired() const = 0;
    virtual std::string getProductType() const = 0;
    virtual std::string getExtraProperty() const = 0; // 用於 CSV 存檔與詳細顯示
};

// 衍生類別：飲料 (Beverage)
class Beverage : public Product {
private:
    int volume;    // 容量 (ml)
    bool isHot;    // 是否為熱飲

public:
    Beverage(const std::string& name, double price, int stock, const std::string& slotCode, int volume, bool isHot);
    
    void dispense() const override;
    bool checkExpired() const override { return false; } // 飲料預設不過期
    std::string getProductType() const override { return "Beverage"; }
    std::string getExtraProperty() const override;
};

// 衍生類別：零食 (Snack)
class Snack : public Product {
private:
    int weight;          // 重量 (g)
    bool hasAllergens;   // 是否包含常見過敏原 (如花生、麩質)

public:
    Snack(const std::string& name, double price, int stock, const std::string& slotCode, int weight, bool hasAllergens);
    
    void dispense() const override;
    bool checkExpired() const override { return false; } // 零食預設不過期
    std::string getProductType() const override { return "Snack"; }
    std::string getExtraProperty() const override;
};

// 衍生類別：鮮食 (FreshFood)
class FreshFood : public Product {
private:
    std::string expiryTime; // 到期時間格式："YYYY-MM-DD HH:MM"

public:
    FreshFood(const std::string& name, double price, int stock, const std::string& slotCode, const std::string& expiryTime);
    
    void dispense() const override;
    bool checkExpired() const override; // 需比對系統時間
    std::string getProductType() const override { return "FreshFood"; }
    std::string getExtraProperty() const override { return expiryTime; }
    std::string getExpiryTime() const { return expiryTime; }
};

#endif // PRODUCT_H
