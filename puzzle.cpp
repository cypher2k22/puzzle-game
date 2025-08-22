#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <random>

// ---------------- Abstract Tile Class ----------------
class Tile {
protected:
    sf::RectangleShape shape;
    sf::Text text;
    sf::Vector2f position;

public:
    Tile(sf::Font& font)
        : text(font, "", 30) // SFML 3 constructor: font first, then string, then size
    {}

    virtual ~Tile() {}

    virtual void draw(sf::RenderWindow& window) = 0;

    virtual void setPosition(sf::Vector2f pos) {
        position = pos;
        shape.setPosition(position);
        text.setPosition(position + sf::Vector2f(15.f, 15.f));
    }

    virtual sf::FloatRect getBounds() const {
        return shape.getGlobalBounds();
    }

    sf::Vector2f getPosition() const { return position; }

    virtual bool isEmpty() const = 0;
};

// ---------------- Number Tile Class ----------------
class NumberTile : public Tile {
private:
    int number;
    bool empty;

public:
    NumberTile(int num, sf::Font& font, bool isEmpty = false)
        : Tile(font), number(num), empty(isEmpty) {

        shape.setSize({100.f, 100.f});
        shape.setFillColor(empty ? sf::Color::Black : sf::Color::Blue);
        shape.setOutlineColor(sf::Color::White);
        shape.setOutlineThickness(2.f);

        text.setString(empty ? "" : std::to_string(number));
        text.setFillColor(sf::Color::White);
    }

    void draw(sf::RenderWindow& window) override {
        window.draw(shape);
        if (!empty) window.draw(text);
    }

    bool isEmpty() const override { return empty; }

    int getNumber() const { return number; }

    void makeEmpty() {
        empty = true;
        shape.setFillColor(sf::Color::Black);
        text.setString("");
    }

    void makeFilled() {
        empty = false;
        shape.setFillColor(sf::Color::Blue);
        text.setString(std::to_string(number));
    }
};

// ---------------- Puzzle Board Class ----------------
class PuzzleBoard {
private:
    std::vector<NumberTile*> tiles;
    int size; // grid size (3 for 3x3)
    sf::Font font;

public:
    PuzzleBoard(int gridSize) : size(gridSize) {
        if (!font.openFromFile("ARIALI.TTF")) {
            std::cout << "Error loading font!" << std::endl;
            exit(-1);
        }

        for (int i = 1; i < size * size; i++)
            tiles.push_back(new NumberTile(i, font));
        tiles.push_back(new NumberTile(0, font, true)); // empty tile

        shuffleTiles();

        for (int i = 0; i < size * size; i++) {
            int row = i / size;
            int col = i % size;
            tiles[i]->setPosition({float(col * 100), float(row * 100)});
        }
    }

    ~PuzzleBoard() {
        for (auto t : tiles) delete t;
    }

    void draw(sf::RenderWindow& window) {
        for (auto t : tiles) t->draw(window);
    }

    void update(sf::Vector2i mousePos) {
        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
            for (int i = 0; i < tiles.size(); i++) {
                if (!tiles[i]->isEmpty() && tiles[i]->getBounds().contains(sf::Vector2f(mousePos))) {
                    int emptyIndex = getEmptyTileIndex();
                    if (isAdjacent(i, emptyIndex)) swapTiles(i, emptyIndex);
                    break;
                }
            }
        }
    }

    bool isSolved() const {
        for (int i = 0; i < tiles.size() - 1; i++)
            if (tiles[i]->getNumber() != i + 1) return false;
        return true;
    }

private:
    void shuffleTiles() {
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(tiles.begin(), tiles.end() - 1, g); // keep last tile empty
    }

    int getEmptyTileIndex() const {
        for (int i = 0; i < tiles.size(); i++)
            if (tiles[i]->isEmpty()) return i;
        return -1;
    }

    bool isAdjacent(int idx1, int idx2) const {
        int row1 = idx1 / size, col1 = idx1 % size;
        int row2 = idx2 / size, col2 = idx2 % size;
        return (abs(row1 - row2) + abs(col1 - col2)) == 1;
    }

    void swapTiles(int idx1, int idx2) {
        std::swap(tiles[idx1], tiles[idx2]);

        sf::Vector2f pos1 = tiles[idx1]->getPosition();
        sf::Vector2f pos2 = tiles[idx2]->getPosition();
        tiles[idx1]->setPosition(pos2);
        tiles[idx2]->setPosition(pos1);
    }
};

// ---------------- Game Class ----------------
class Game {
private:
    sf::RenderWindow window;
    PuzzleBoard board;

public:
    Game() : window(sf::VideoMode({300, 300}), "Sliding Puzzle"), board(3) {}

    void run() {
        while (window.isOpen()) {
            handleEvents();
            update();
            render();
        }
    }

private:
    void handleEvents() {
        while (auto event = window.pollEvent())
            if (event->is<sf::Event::Closed>()) window.close();
    }

    void update() {
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        board.update(mousePos);

        if (board.isSolved()) {
            std::cout << "Puzzle Solved!" << std::endl;
            window.close();
        }
    }

    void render() {
        window.clear(sf::Color::Black);
        board.draw(window);
        window.display();
    }
};

// ---------------- Main ----------------
int main() {
    Game game;
    game.run();
    return 0;
}