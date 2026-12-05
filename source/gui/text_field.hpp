#pragma once
#include <string>
#include "widget.hpp"

void appendUtf8(std::string& out, char32_t c) {
	if (c < 0x80) { //latin
        out.push_back(static_cast<char>(c));
        return;
    }

	int count = (c < 0x800) ? 1 : (c < 0x10000) ? 2 : 3; //сyrillic/others/symbols,emojies
	int shift = count * 6;

	out.push_back(char((0xF0 << (3 - count)) | (c >> shift)));

	while (shift > 0) {
        shift -= 6;
        out.push_back(char(0x80 | ((c >> shift) & 0x3F)));
    }
}

void popUtf8(std::string& text) {
	if (text.empty()) return;
	std::size_t i = text.size() - 1;
	while (i > 0 && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80) --i;
	text.erase(i);
}

class TextField : public widget {
private:
	std::string text;
	std::string placeholder = "...";
	bool focused = false;
	bool submitted = false;

public:
	TextField() = default;
	~TextField() {}

	void setPlaceholder(const std::string& p) { placeholder = p; }
	std::string getText() const { return text; }
	void clear() { text.clear(); }

	bool takeSubmit() {
		const bool result = submitted;
		submitted = false;
		return result;
	}

	bool handleEvent(const Event& e) override {
		if (e.type == MousePressed && e.button == MouseButton::Left) {
			focused = contains(e.mouse);
			return true;
		}

		if (!focused) return false;

		if (e.type == TextEntered) {
			if (e.unicode >= 32 && e.unicode != 127) appendUtf8(text, e.unicode);
			return true;
		}
		if (e.type == KeyPressed) {
			if (e.key == Backspace) { popUtf8(text); return true; }
			if (e.key == Enter) { submitted = true; return true; }
		}
		return false;
	}

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;

		sf::RectangleShape box(sf::Vector2f(size.x, size.y));
		box.setPosition(sf::Vector2f(pos.x, pos.y));
		box.setFillColor(sf::Color(255, 255, 255));
		box.setOutlineThickness(1.f);
		box.setOutlineColor(focused ? sf::Color(217, 138, 146) : sf::Color(200, 192, 184));
		target.draw(box);

		sf::Font& font = Fonts::getFont(Body);
		const float textY = pos.y + (size.y - 16.f) * 0.5f;

		if (text.empty()) {
			drawText(target, font, placeholder, Vec2(pos.x + 10.f, textY), 14, sf::Color(182, 172, 163));
			return;
		}

		drawText(target, font, text, Vec2(pos.x + 10.f, textY), 14, sf::Color(74, 59, 51));

		if (focused) {
			sf::RectangleShape caret(sf::Vector2f(1.f, 16.f));
			caret.setPosition(sf::Vector2f(pos.x + 12.f + textWidth(font, text, 14), pos.y + 7.f));
			caret.setFillColor(sf::Color(74, 59, 51));
			target.draw(caret);
		}
	}
};