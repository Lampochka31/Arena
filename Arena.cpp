#define NOMINMAX
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <limits>
#include <stdexcept>
#include <algorithm>
#ifdef _WIN32
#include <Windows.h>
#endif

using namespace std;

class Hero {
protected:
    string name;
    int hp;
    int maxHp;
    int attackPower;
    int armor;
    bool defending;   
    int attackCount;  

public:
    Hero(string n, int h, int atk, int arm)
        : name(n), hp(h), maxHp(h), attackPower(atk), armor(arm),
        defending(false), attackCount(0) {
    }

    virtual ~Hero() {}

    string getName() const { return name; }
    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    int getArmor() const { return armor; }
    bool isAlive() const { return hp > 0; }

    virtual string getClassName() const = 0;
    virtual string getAbilityInfo() const = 0;

    virtual int calcDamage(const Hero& target) {
        int dmg = attackPower - target.getArmor() / 2;
        return max(dmg, 1);
    }

    void attack(Hero& target) {
        attackCount++;
        int dmg = calcDamage(target);
        target.takeDamage(dmg);
        cout << "  " << name << " атакует " << target.getName()
            << " и наносит " << dmg << " урона!" << endl;
    }

    void takeDamage(int dmg) {
        if (defending) {
            dmg = max(dmg / 2, 1);
            cout << "  " << name << " в защитной стойке, урон снижен до " << dmg << "." << endl;
        }
        hp = max(hp - dmg, 0);
    }

    void defend() {
        defending = true;
        cout << "  " << name << " встаёт в защиту: следующий удар будет ослаблен вдвое." << endl;
    }

    void startTurn() { defending = false; }

    void printStatus() const {
        cout << name << " (" << getClassName() << ")  HP: " << hp << "/" << maxHp
            << "  Броня: " << armor << endl;
    }
};

class Archer : public Hero {
public:
    Archer() : Hero("Робин", 90, 20, 3) {}
    string getClassName() const override { return "Лучник"; }
    string getAbilityInfo() const override { return "каждая 3-я атака - меткий выстрел (x1.5 урона)"; }

    int calcDamage(const Hero& target) override {
        int dmg = Hero::calcDamage(target);
        if (attackCount % 3 == 0) {
            cout << "  Меткий выстрел!" << endl;
            dmg = dmg * 3 / 2;
        }
        return dmg;
    }
};

class Warrior : public Hero {
public:
    Warrior() : Hero("Конан", 130, 17, 12) {}
    string getClassName() const override { return "Воин"; }
    string getAbilityInfo() const override { return "много здоровья и высокая броня"; }
};

class Mage : public Hero {
public:
    Mage() : Hero("Мерлин", 75, 24, 1) {}
    string getClassName() const override { return "Маг"; }
    string getAbilityInfo() const override { return "магический урон игнорирует броню"; }

    int calcDamage(const Hero& target) override {
        (void)target;
        return attackPower;
    }
};


int readChoice(int minV, int maxV) {
    int value;
    if (!(cin >> value)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw invalid_argument("Нужно ввести число!");
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (value < minV || value > maxV)
        throw out_of_range("Такого пункта нет в меню!");
    return value;
}

int askChoice(int minV, int maxV) {
    while (true) {
        try {
            cout << "> ";
            return readChoice(minV, maxV);
        }
        catch (const exception& e) {
            cout << "Ошибка: " << e.what() << " Попробуйте снова." << endl;
        }
    }
}

unique_ptr<Hero> createHero(int index) {
    switch (index) {
    case 1: return make_unique<Archer>();
    case 2: return make_unique<Warrior>();
    default: return make_unique<Mage>();
    }
}

void printHeroList() {
    vector<unique_ptr<Hero>> list;
    for (int i = 1; i <= 3; i++) list.push_back(createHero(i));
    for (size_t i = 0; i < list.size(); i++) {
        cout << " " << i + 1 << " - " << list[i]->getName() << ", "
            << list[i]->getClassName() << " (HP " << list[i]->getMaxHp()
            << ", броня " << list[i]->getArmor() << ")" << endl
            << "     Умение: " << list[i]->getAbilityInfo() << endl;
    }
}

void enemyTurn(Hero& enemy, Hero& player, bool& enemyDefendedLast) {
    enemy.startTurn();
    if (enemy.getHp() < enemy.getMaxHp() * 3 / 10 && !enemyDefendedLast) {
        enemy.defend();
        enemyDefendedLast = true;
    }
    else {
        enemy.attack(player);
        enemyDefendedLast = false;
    }
}

bool battle(Hero& player, Hero& enemy) {
    bool enemyDefendedLast = false;
    int round = 1;

    while (player.isAlive() && enemy.isAlive()) {
        cout << "\n===== Раунд " << round++ << " =====" << endl;
        player.printStatus();
        enemy.printStatus();

        cout << "\nВаше действие:\n 1 - Атака\n 2 - Защита" << endl;
        int action = askChoice(1, 2);

        player.startTurn();
        cout << endl;
        if (action == 1) player.attack(enemy);
        else player.defend();

        if (!enemy.isAlive()) break;

        enemyTurn(enemy, player, enemyDefendedLast);
    }
    return player.isAlive();
}

int main() {
#ifdef _WIN32
    setlocale(LC_ALL, "Russian");
    SetConsoleOutputCP(65001);
#endif

    cout << "*** АРЕНА ГЕРОЕВ ***" << endl;
    bool gameOver = false;

    do {
        cout << "\n--- Главное меню ---\n 1 - Выбрать персонажа\n 0 - Выход" << endl;
        int menu = askChoice(0, 1);
        if (menu == 0) break;

        cout << "\nВыберите вашего героя:" << endl;
        printHeroList();
        unique_ptr<Hero> player = createHero(askChoice(1, 3));

        cout << "\nВыберите соперника:" << endl;
        printHeroList();
        unique_ptr<Hero> enemy = createHero(askChoice(1, 3));
       
        cout << "\nНа арене: " << player->getName() << " (" << player->getClassName()
            << ") против " << enemy->getName() << " (" << enemy->getClassName() << ")!" << endl;

        if (battle(*player, *enemy)) {
            cout << "\n*** ПОБЕДА! Вы выиграли бой! ***" << endl;
        }
        else {
            cout << "\n*** ПОРАЖЕНИЕ! Вы проиграли сражение. Игра окончена. ***" << endl;
            gameOver = true;
        }
    } while (!gameOver);

    cout << "\nСпасибо за игру!" << endl;
    return 0;
}