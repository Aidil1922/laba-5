#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <ctime>
#include <stdexcept>
#include <string>
#include <locale>
#include <sstream>
#include <memory>

using namespace std;

// ---------- IFormattable и prettyPrint ----------

class IFormattable {
public:
    virtual ~IFormattable() = default;
    virtual std::string format() const = 0;
};

void prettyPrint(const IFormattable& object) {
    std::cout << object.format() << std::endl;
}

// ---------- Карта ----------

enum class Suit { Hearts, Diamonds, Clubs, Spades };
enum class Rank {
    Two = 2, Three, Four, Five, Six, Seven, Eight, Nine, Ten,
    Jack, Queen, King, Ace
};

class Card {
    Rank rank;
    Suit suit;
public:
    Card(Rank r = Rank::Two, Suit s = Suit::Hearts) : rank(r), suit(s) {}

    int value() const {
        if (rank >= Rank::Two && rank <= Rank::Ten)
            return static_cast<int>(rank);
        if (rank == Rank::Ace)
            return 11;
        return 10;
    }

    bool isAce() const { return rank == Rank::Ace; }

    friend ostream& operator<<(ostream& os, const Card& c) {
        switch (c.rank) {
        case Rank::Ten:   os << "10"; break;
        case Rank::Jack:  os << "J";  break;
        case Rank::Queen: os << "Q";  break;
        case Rank::King:  os << "K";  break;
        case Rank::Ace:   os << "A";  break;
        default: os << static_cast<int>(c.rank); break;
        }

        switch (c.suit) {
        case Suit::Hearts:   os << u8"\u2665"; break;
        case Suit::Diamonds: os << u8"\u2666"; break;
        case Suit::Clubs:    os << u8"\u2663"; break;
        case Suit::Spades:   os << u8"\u2660"; break;
        }
        return os;
    }
};

// ---------- Колода ----------

class Deck {
    vector<Card> cards;
    size_t index;
public:
    Deck(int cardsCount = 52) : index(0) {
        cards.reserve(52);
        for (int s = 0; s < 4; ++s) {
            for (int r = static_cast<int>(Rank::Two); r <= static_cast<int>(Rank::Ace); ++r) {
                cards.emplace_back(static_cast<Rank>(r), static_cast<Suit>(s));
            }
        }
        shuffle();
    }

    void shuffle() {
        static std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));
        std::shuffle(cards.begin(), cards.end(), rng);
        index = 0;
    }

    bool empty() const { return index >= cards.size(); }
    int remaining() const { return static_cast<int>(cards.size() - index); }

    Card draw() {
        if (empty()) {
            throw runtime_error("Deck is empty");
        }
        return cards[index++];
    }
};

// ---------- Адаптер класса для Deck ----------

class DeckClassAdapter : public Deck, public IFormattable {
public:
    using Deck::Deck;

    std::string format() const override {
        std::ostringstream oss;
        oss << "DeckClassAdapter: remaining cards = " << remaining();
        return oss.str();
    }
};

// ---------- Адаптер объекта для Deck ----------

class DeckObjectAdapter : public IFormattable {
    const Deck& deck;
public:
    explicit DeckObjectAdapter(const Deck& d) : deck(d) {}

    std::string format() const override {
        std::ostringstream oss;
        oss << "DeckObjectAdapter: remaining cards = " << deck.remaining();
        return oss.str();
    }
};

// ---------- Shoe (коллекция колод) ----------

class Shoe {
    vector<Deck> decks;
public:
    Shoe() {
        for (int i = 0; i < 4; ++i)
            decks.emplace_back(52);
    }

    Card draw(int& fromDeckIndex) {
        for (size_t i = 0; i < decks.size(); ++i) {
            if (!decks[i].empty()) {
                fromDeckIndex = static_cast<int>(i);
                return decks[i].draw();
            }
        }
        throw runtime_error("All decks are empty");
    }

    void printDecksCount() const {
        cout << "Колоды: ";
        for (const auto& d : decks) {
            cout << "[" << d.remaining() << "] ";
        }
        cout << "\n";
    }

    const Deck& getDeck(size_t i = 0) const {
        return decks.at(i);
    }
};

// ---------- Рука (коллекция карт через shared_ptr) ----------

class BustException : public std::runtime_error {
public:
    BustException() : std::runtime_error("Перебор!") {}
};

class Hand {
    vector<shared_ptr<Card>> cards;
public:
    void clear() { cards.clear(); }

    void addCard(const Card& c) {
        cards.push_back(std::make_shared<Card>(c));
    }

    bool isPairOfAces() const {
        return cards.size() == 2 && cards[0]->isAce() && cards[1]->isAce();
    }

    int value() const {
        int total = 0;
        int aces = 0;
        for (const auto& p : cards) {
            total += p->value();
            if (p->isAce()) ++aces;
        }
        while (total > 21 && aces > 0) {
            total -= 10;
            --aces;
        }
        return total;
    }

    bool isBlackjack() const {
        return cards.size() == 2 && value() == 21;
    }

    bool isBust() const {
        return value() > 21;
    }

    void printHidden() const {
        if (cards.empty()) return;
        cout << *cards[0] << " ??";
    }

    void print() const {
        for (const auto& p : cards) {
            cout << *p << " ";
        }
    }
};

// ---------- Игрок и дилер ----------

class Player {
    Hand hand;
    int balance;
    int bet;
    bool doubled;
public:
    Player(int start = 10000)
        : balance(start), bet(0), doubled(false) {
    }

    void resetForRound() {
        hand.clear();
        bet = 0;
        doubled = false;
    }

    void placeBet(int amount) {
        bet = amount;
        balance -= amount;
    }

    void doubleBet() {
        balance -= bet;
        bet *= 2;
        doubled = true;
    }

    bool isDoubled() const { return doubled; }
    Hand& getHand() { return hand; }
    const Hand& getHand() const { return hand; }

    int getBalance() const { return balance; }
    int getBet() const { return bet; }

    void win() { balance += bet * 2; }
    void winBlackjack() { balance += static_cast<int>(bet * 2.5); }
    void push() { balance += bet; }
};

class Dealer {
    Hand hand;
public:
    void resetForRound() { hand.clear(); }
    Hand& getHand() { return hand; }
    const Hand& getHand() const { return hand; }

    void play(Shoe& shoe) {
        while (hand.value() < 17) {
            int idx;
            hand.addCard(shoe.draw(idx));
        }
    }
};

// ---------- Игра (коллекция игроков через vector<unique_ptr>) ----------

class Game {
    Shoe shoe;
    Dealer dealer;
    vector<unique_ptr<Player>> players;
public:
    Game() {
        players.emplace_back(std::make_unique<Player>(20000));
    }

    Player& currentPlayer() { return *players[0]; }
    const Player& currentPlayer() const { return *players[0]; }

    void run() {
        std::setlocale(LC_ALL, "Russian");
        cout << "BlackJack. Вариант: Пара тузов, Европейский, Дабл\n";

        while (true) {
            if (currentPlayer().getBalance() <= 0) {
                cout << "У вас закончились деньги.\n";
                break;
            }

            cout << "\nВаша ставка? ";
            int bet;
            cin >> bet;
            if (!cin || bet <= 0 || bet > currentPlayer().getBalance()) {
                cout << "Неверная ставка.\n";
                cin.clear();
                cin.ignore(1000, '\n');
                continue;
            }

            currentPlayer().resetForRound();
            dealer.resetForRound();
            currentPlayer().placeBet(bet);

            dealInitial();

            shoe.printDecksCount();
            cout << "Дилер: ";
            dealer.getHand().printHidden();
            cout << "\nВы: ";
            currentPlayer().getHand().print();
            cout << "\n";

            if (currentPlayer().getHand().isBlackjack()) {
                cout << "BlackJack! ";
                if (!dealer.getHand().isBlackjack()) {
                    cout << "Вы выиграли (BJ)!\n";
                    currentPlayer().winBlackjack();
                }
                else {
                    cout << "У дилера тоже BJ. Ровно.\n";
                    currentPlayer().push();
                }
                cout << "Всего: " << currentPlayer().getBalance() << ".\n";
            }
            else {
                bool playerBust = false;
                try {
                    playerTurn();
                }
                catch (const BustException&) {
                    cout << "Перебор! Вы проиграли.\n";
                    playerBust = true;
                }

                if (!playerBust) {
                    dealerTurnAndResult();
                }
            }

            cout << "\nСыграть еще? (1/2) ";
            char ch;
            cin >> ch;
            if (ch != '1')
                break;
        }
    }

private:
    void dealInitial() {
        int idx;
        currentPlayer().getHand().addCard(shoe.draw(idx));
        dealer.getHand().addCard(shoe.draw(idx));
        currentPlayer().getHand().addCard(shoe.draw(idx));
        dealer.getHand().addCard(shoe.draw(idx));
    }

    void playerTurn() {
        while (true) {
            shoe.printDecksCount();
            cout << "Дилер: ";
            dealer.getHand().printHidden();
            cout << "\nВы: ";
            currentPlayer().getHand().print();
            cout << " (" << currentPlayer().getHand().value() << ")\n";

            bool canSplit = currentPlayer().getHand().isPairOfAces();

            cout << "1. Хватит\n2. Еще\n";
            if (canSplit)
                cout << "3. Сплит?\n";
            if (!currentPlayer().isDoubled())
                cout << "4. Дабл\n";

            int choice;
            cin >> choice;

            if (choice == 1) {
                break;
            }
            else if (choice == 2) {
                int idx;
                currentPlayer().getHand().addCard(shoe.draw(idx));
                if (currentPlayer().getHand().isBust()) {
                    throw BustException();
                }
            }
            else if (choice == 3 && canSplit) {
                cout << "Сплит пары тузов (демонстрация правила).\n";
            }
            else if (choice == 4 && !currentPlayer().isDoubled()) {
                currentPlayer().doubleBet();
                int idx;
                currentPlayer().getHand().addCard(shoe.draw(idx));
                if (currentPlayer().getHand().isBust()) {
                    throw BustException();
                }
                break;
            }
            else {
                cout << "Неверный выбор.\n";
            }
        }
    }

    void dealerTurnAndResult() {
        cout << "\nКолоды: ";
        shoe.printDecksCount();
        cout << "Дилер открывается: ";
        dealer.getHand().print();
        cout << " (" << dealer.getHand().value() << ")\n";

        dealer.play(shoe);

        cout << "Дилер: ";
        dealer.getHand().print();
        cout << " (" << dealer.getHand().value() << ")\n";

        int playerVal = currentPlayer().getHand().value();
        int dealerVal = dealer.getHand().value();

        if (dealerVal > 21) {
            cout << "У дилера перебор! Вы выиграли.\n";
            currentPlayer().win();
        }
        else if (dealerVal == playerVal) {
            cout << "Ровно.\n";
            currentPlayer().push();
        }
        else if (playerVal > dealerVal) {
            cout << "Поздравляем! Вы выиграли!\n";
            currentPlayer().win();
        }
        else {
            cout << "Вы проиграли по очкам.\n";
        }

        cout << "Ваш выигрыш/проигрыш обработан. Всего: "
            << currentPlayer().getBalance() << ".\n";
    }
};

int main() {
    DeckClassAdapter classAdapterDeck;
    prettyPrint(classAdapterDeck);

    Deck simpleDeck;
    DeckObjectAdapter objectAdapterDeck(simpleDeck);
    prettyPrint(objectAdapterDeck);

    Game g;
    g.run();
    return 0;
}
