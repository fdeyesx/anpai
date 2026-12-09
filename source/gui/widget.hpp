#pragma once
#include <iostream>
#include <string> 
#include <SFML/Graphics.hpp>
#include "common/vector.hpp"
#include "common/types.hpp"
#include "common/event_dispatcher.hpp"

#define FSIZE 2
#define POINT_COUNT 20

class Fonts {
private:
	sf::Font fonts_[FSIZE];
	bool loaded_[2] = {false, false};
	static std::unique_ptr<Fonts> instance_;
public:
	Fonts() = default;
	~Fonts() = default;

	static Fonts& instance() {
        if (!instance_) instance_ = std::make_unique<Fonts>();
        return *instance_;
    }

	void load(const std::string& displayPath, const std::string& bodyPath) {
		loaded_[0] = fonts_[0].openFromFile(displayPath);
		loaded_[1] = fonts_[1].openFromFile(bodyPath);
		if (!loaded_[0] || !loaded_[1]) throw FontLoadFailed();
	}
	
	static sf::Font& getFont(FontId id) {
		int index = (id == Display) ? 0 : 1;
		Fonts& inst = instance();
		return inst.fonts_[inst.loaded_[index] ? index : 0];
	}
};

inline std::unique_ptr<Fonts> Fonts::instance_ = nullptr;

class widget {
protected:
	Vec2 pos{ 0.f, 0.f };
	Vec2 size{ 0.f, 0.f };
	bool visible = true;
public:
	widget() = default;
	virtual ~widget() {};

	virtual void draw(sf::RenderTarget& target) = 0;
	virtual bool handleEvent(const Event& e) {
		return false;
	};
	bool contains(Vec2 v) const {
		return v.x >= pos.x && v.x <= pos.x + size.x && v.y >= pos.y && v.y <= pos.y + size.y;
	}

	void setPosition(Vec2 p) { pos = p; }
	void setSize(Vec2 s) { size = s; }
	Vec2 getPosition() const { return pos; }
	Vec2 getSize() const { return size; }
};


void drawRoundRect(sf::RenderTarget& target, sf::FloatRect r, float radius, sf::Color color) {
	if (radius <= 0.5f) {
		sf::RectangleShape shape(r.size);;
		shape.setPosition(sf::Vector2f(r.position));
		shape.setFillColor(color);
		target.draw(shape);
		return;
	}

	sf::RectangleShape horizontal(sf::Vector2f(r.size.x, r.size.y - 2 * radius));
	horizontal.setPosition(sf::Vector2f(r.position.x, r.position.y + radius));;
	horizontal.setFillColor(color);
	target.draw(horizontal);

	sf::RectangleShape vertical(sf::Vector2f(r.size.x - 2 * radius, r.size.y));
	vertical.setPosition(sf::Vector2f(r.position.x + radius, r.position.y));
	vertical.setFillColor(color);
	target.draw(vertical);

	sf::CircleShape corner(radius, POINT_COUNT);
	corner.setFillColor(color);
	float offsets[4][2] = {
		{0.f,0.f}, //left top angle
		{ r.size.x - 2 * radius, 0.f }, //right top angle
		{ 0.f, r.size.y - 2 * radius }, // left bottom angle
		{ r.size.x - 2 * radius, r.size.y - 2 * radius } //right bottom angle
	};
	for (int i = 0; i < 4; i++) {
		corner.setPosition(sf::Vector2f(r.position.x + offsets[i][0], r.position.y + offsets[i][1]));
		target.draw(corner);
	}
}

void drawShadow(sf::RenderTarget& target, sf::FloatRect r, float radius) {
	sf::RectangleShape shadow(sf::Vector2f(r.size.x, r.size.y));
	shadow.setPosition(sf::Vector2f(r.position.x + 4.f, r.position.y + 4.f));
	shadow.setFillColor(sf::Color(0, 0, 0, 50));
	target.draw(shadow);
}

void drawText(sf::RenderTarget& target, sf::Font& font, std::string text, Vec2 pos, int size, sf::Color color) {
	sf::Text t(font, sf::String::fromUtf8(text.begin(), text.end()), static_cast<unsigned>(size));
	t.setPosition(sf::Vector2f(pos.x, pos.y));
	t.setFillColor(color);
	target.draw(t);
}

float textWidth(const sf::Font& font, const std::string& text, unsigned size) {
	sf::Text t(font, sf::String::fromUtf8(text.begin(), text.end()), size);
	return t.getLocalBounds().size.x;
}

class Button : public widget {
private:
	std::string label;
	sf::RectangleShape shape;
public:
	Button() = default;
	~Button() {};

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;
		shape.setPosition(sf::Vector2f(pos.x, pos.y));
		shape.setSize(sf::Vector2f(size.x, size.y));
		shape.setFillColor(sf::Color(244, 240, 234));
		target.draw(shape);
	}
};

class PillButton : public widget, public events::EventDispatcher<events::ClickEvent> {
private:
	std::string label;
	Color fill = Color(244, 240, 234);
	Color textColor = Color(74, 59, 51);
	bool hovered = false;
	bool clicked = false;
public:
	PillButton() = default;
	PillButton(std::string label, Vec2 position, Vec2 box): label(label) {
		pos = position;
		size = box;
	}

	~PillButton() {};

	void setLabel(std::string& l) { label = l; }
	std::string getLabel() const { return label; }

	bool takeClick() {
		bool result = clicked;
		clicked = false;
		return result;
	}

	bool handleEvent(const Event& e) override {
		if (e.type == MouseMoved) {
			hovered = contains(e.mouse);
		}
		else if (e.type == MousePressed && e.button == MouseButton::Left) {
			if (contains(e.mouse)){
				clicked = true;
				events::ClickEvent event(static_cast<int>(e.mouse.x), static_cast<int>(e.mouse.y));
				dispatch(event);
			} 
		}
		return false;
	}

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;

		Color currentFill = fill;
		if (hovered) currentFill = Color(fill.r - 8, fill.g - 8, fill.b - 8, fill.a);

		drawRoundRect(target, sf::FloatRect(pos, size), size.y * 0.5f, currentFill);
		sf::Font& font = Fonts::getFont(Body);
		float w = textWidth(font, label, 15);
		drawText(target, font, label, { pos.x + (size.x - w) * 0.5f, pos.y + size.y * 0.5f - 10.f }, 15, textColor);
	}
};

class Label : public widget {
private:
	std::string text;
	int fontSize = 15;
	Color color = Color(74, 59, 51);
	FontId fontId = Body;
public:
	Label() = default;
	Label(std::string t, int fontSize, Color color, FontId fontId = Body)
		: text(t), fontSize(fontSize), color(color), fontId(fontId) {
	}

	void setText(const std::string& t) { text = t; }
	void setColor(Color c) { color = c; }
	std::string getText() const { return text; }

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;
		
		drawText(target, Fonts::getFont(fontId), text, pos, fontSize, color);
	}
};

struct CheckBox {
	bool checked = false;
};

class Panel : public widget {
private:
	std::string title;
	Color accent = Color(247, 215, 222);
	Color paper = Color(255, 255, 255);

public:
	Panel() = default;
	Panel(std::string title, Color accent) : title(title), accent(accent) {}

	void setTitle(const std::string& t) { title = t; }
	void setAccent(Color a) { accent = a; }
	void setPaper(Color p) { paper = p; }
	std::string getTitle() const { return title; }

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;

		const sf::FloatRect box(pos, size);
		drawShadow(target, box, 14.f);
		drawRoundRect(target, box, 14.f, paper);

		drawRoundRect(target, sf::FloatRect({ pos.x + 12.f, pos.y + 12.f }, { size.x - 24.f, 30.f }), 8.f, accent);

		drawText(target, Fonts::getFont(Display), title, { pos.x + 24.f, pos.y + 17.f }, 17, Color(74, 59, 51, 255));
	}
};

class BackgroundBanner : public widget {
private:
	sf::Texture texture;
	bool hasImage_ = false;
	std::string title;
	Color top = Color(155, 196, 214);
	Color bottom = Color(214, 233, 240);
public:
	BackgroundBanner() = default;

	bool loadImage(const std::string& path) {
		hasImage_ = texture.loadFromFile(path);
		return hasImage_;
	}

	void setTitle(const std::string& t) { title = t; }
	void setGradient(Color t, Color b) { top = t; bottom = b; }
	bool hasImage() const {
		return hasImage_;
	}

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;

		if (hasImage_) {
			const sf::Vector2u s = texture.getSize();
			const sf::Vector2u ts = target.getSize();
			if (s.x > 0 && s.y > 0) {
				const float scale = std::max(size.x / s.x, size.y / s.y);
				sf::Sprite sprite(texture);
				sprite.setScale(sf::Vector2f(scale, scale));
				sprite.setPosition(sf::Vector2f(pos.x - (s.x * scale - size.x) * 0.5f, pos.y - (s.y * scale - size.y) * 0.5f));

				sf::View view = target.getView();
				view.setScissor(sf::FloatRect( { pos.x/ts.x, pos.y/ts.y }, { size.x/ts.x, size.y/ts.y }));
				const sf::View old = target.getView();
				target.setView(view);
				target.draw(sprite);
				target.setView(old);
			}
		}
		else {
			sf::VertexArray gradient(sf::PrimitiveType::TriangleStrip);
			sf::Vertex v;

			v.color = top;
			v.position = sf::Vector2f(pos.x, pos.y);
			gradient.append(v);

			v.position = sf::Vector2f(pos.x + size.x, pos.y);
			gradient.append(v);

			v.color = bottom;
			v.position = sf::Vector2f(pos.x, pos.y + size.y);
			gradient.append(v);

			v.position = sf::Vector2f(pos.x + size.x, pos.y + size.y);
			gradient.append(v);

			target.draw(gradient);
		}

		if (!title.empty()) {
			drawText(target, Fonts::getFont(Display), title, { pos.x + 110.f, pos.y + size.y + 34.f }, 32, Color(74, 59, 51));
		}
	}
};

class NavigationBar : public widget {
private:
	int count = 5;
	int selected = 0;

	float getStep() const { return 26.f; }
	float getRadius() const { return 7.f; }
public:
	NavigationBar() = default;
	NavigationBar(int c) : count(c) {}

	int getSelected() const { return selected; }
	void setSelected(int index) {
		if (index >= 0 && index < count) selected = index;
	}

	bool handleEvent(const Event& e) override {
		if (e.type == MousePressed && e.button == MouseButton::Left) {
			if (contains(e.mouse)) {
				int flag = 0;
				for (int i = 0; i < count && flag == 0; ++i) {
					float itemY = pos.y + i * getStep();
					if (e.mouse.y >= itemY && e.mouse.y < itemY + getStep()) {
						selected = i;
						flag = 1;
					}
				}
			}
		}
		return false;
	}

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;

		const sf::Color active(74, 59, 51);
		const sf::Color inactive(182, 172, 163);
		const float r = getRadius();

		for (int i = 0; i < count; ++i) {
			const bool isActive = (i == selected);

			sf::CircleShape dot(isActive ? r : r * 0.66f, 24);
			dot.setOrigin(sf::Vector2f(dot.getRadius(), dot.getRadius()));
			dot.setPosition(sf::Vector2f(pos.x + r, pos.y + r + i * getStep()));
			dot.setFillColor(isActive ? active : inactive);
			target.draw(dot);

			if (isActive) {
				sf::CircleShape ring(r + 3.f, 24);
				ring.setOrigin(sf::Vector2f(ring.getRadius(), ring.getRadius()));
				ring.setPosition(sf::Vector2f(pos.x + r, pos.y + r + i * getStep()));
				ring.setFillColor(sf::Color::Transparent);
				ring.setOutlineColor(sf::Color(217, 138, 146));
				target.draw(ring);
			}
		}
	}
};

class BarChart : public widget{
private:
	Array<double> values;
	Array<std::string> labels;

	Color barColor = Color(217, 138, 146);
	Color axisColor = Color(231, 225, 218);
	Color labelColor = Color(138, 126, 116);
	Color maxColor = Color(182, 172, 163);

	bool showLabels = true;
	bool showMaxValue = true;
	float labelSize = 11.f;
public:
	BarChart() = default;
	~BarChart() {};

	void setData(const Array<double>& v, const Array<std::string>& l) {
		values = v;
		labels = l;
	}

	void setBarColor(Color color) { barColor = color; }
	void setShowLabels(bool value) { showLabels = value; }
	void setShowMaxValue(bool value) { showMaxValue = value; }
	void setLabelSize(float size) { labelSize = size; }

	bool isEmpty() const { return values.getsize() == 0; }

	double maxValue() const {
		double best = 0.0;
		for (int i = 0; i < values.getsize(); ++i) {
			if (values[i] > best) best = values[i];
		}
		return best;
	}

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;
		if (values.getsize() == 0) return;
		sf::Font& body = Fonts::getFont(Body);
		double top = maxValue();
		if (top <= 0.0) top = 1.0;

		const float step = size.x / values.getsize();
		const float barWidth = step * 0.6f;
		const float baseY = pos.y + size.y;

		sf::RectangleShape axis(sf::Vector2f(size.x, 1.f));
		axis.setPosition(sf::Vector2f(pos.x, baseY));
		axis.setFillColor(sf::Color(axisColor.r, axisColor.g, axisColor.b, axisColor.a));
		target.draw(axis);

		for (int i = 0; i<values.getsize(); i++){
			const float ratio = (float)(values[i] / top);
			const float barHeight = ratio * (size.y - 10.f);

			if(barHeight > 0.5f){
				sf::RectangleShape bar(sf::Vector2f(barWidth, barHeight));
				bar.setPosition(sf::Vector2f(pos.x + i * step + (step - barWidth) * 0.5f, baseY - barHeight));
				bar.setFillColor(sf::Color(barColor.r, barColor.g, barColor.b, barColor.a));
				target.draw(bar);
			}

			if (showLabels && i < labels.getsize() && !labels[i].empty()) {
				const float width = textWidth(body, labels[i], static_cast<unsigned>(labelSize));
				drawText(target, body, labels[i], Vec2(pos.x + i * step + (step - width) * 0.5f, baseY + 6.f), static_cast<int>(labelSize), sf::Color(labelColor.r, labelColor.g, labelColor.b, labelColor.a));
			}
		}

		if (showMaxValue) {
			const std::string text = std::to_string(static_cast<int>(maxValue())) + " мин";
			drawText(target, body, text, Vec2(pos.x, pos.y - 18.f), 12, sf::Color(maxColor.r, maxColor.g, maxColor.b, maxColor.a));
		}
	}
};

class ProgressRing : public widget {
private:
	double ratio = 0.0;
	float thickness = 8.f;
	Color track = Color(240, 236, 230);
	Color fill = Color(217, 138, 146);

	static void drawArc(sf::RenderTarget& target, float cx, float cy, float radius, float thickness, float ratio, Color color) {
		if (ratio <= 0.f) return;
		if (ratio > 1.f) ratio = 1.f;

		const float pi = 3.14159265f;
		const int segments = 96;
		const int count = static_cast<int>(segments * ratio) + 1;
		const float inner = radius - thickness;
		const sf::Color sfColor(color.r, color.g, color.b, color.a);

		std::vector<sf::Vertex> v;
		v.reserve((count + 1) * 2);

		for (int i = 0; i <= count; ++i) {
    		const float t = ratio * static_cast<float>(i) / static_cast<float>(count);
    		const float angle = (-90.f + 360.f * t) * pi / 180.f;
    		const float cs = std::cos(angle);
    		const float sn = std::sin(angle);

    		v.push_back({{cx + inner * cs, cy + inner * sn}, sfColor});
    		v.push_back({{cx + radius * cs, cy + radius * sn}, sfColor});
		}
		target.draw(v.data(), v.size(), sf::PrimitiveType::TriangleStrip);
	}

public:
	ProgressRing() = default;
	~ProgressRing() {}

	void setRatio(double value) {
		if (value < 0.0) value = 0.0;
		if (value > 1.0) value = 1.0;
		ratio = value;
	}
	double getRatio() const { return ratio; }

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;

		const float radius = (size.x < size.y ? size.x : size.y) * 0.5f;
		const float cx = pos.x + radius;
		const float cy = pos.y + radius;

		drawArc(target, cx, cy, radius, thickness, 1.0f, track);
		drawArc(target, cx, cy, radius, thickness, static_cast<float>(ratio), fill);

		std::string percent = std::to_string(static_cast<int>(ratio * 100.0 + 0.5)) + "%";
		sf::Font& font = Fonts::getFont(Display);
		const float w = textWidth(font, percent, 13);
		drawText(target, font, percent, Vec2(cx - w * 0.5f, cy - 8.f), 13, sf::Color(74, 59, 51));
	}
};

class Scroller: public widget{ //Later
private:
	Array<std::unique_ptr<widget>> items;
	float offsetY = 0.f;
	float contentH = 0.f;
	float gap = 10.f;

	void offset(){
		float max = (contentH > size.y) ? contentH - size.y : 0.f;
		if (offsetY < 0.f) offsetY = 0.f;
		if (offsetY > max) offsetY = max;
	}

	void relayout() {
		float y = 0.f;
		for (int i = 0; i < items.getsize(); ++i) {
			items[i]->setPosition({ pos.x, pos.y + y - offsetY });
			y += items[i]->getSize().y + gap;
		}
		contentH = y;
		offset();
	}
public:
	Scroller() = default;
	~Scroller() = default;

	void addItem(std::unique_ptr<widget> w) {
		items.push_back(std::move(w));
		relayout();
	}

	void scrollBy(float dy) {
		offsetY += dy;
		offset();
		relayout();
	}

	bool handleEvent(const Event& e) override {
		if (!contains(e.mouse)) return false;

		for (int i = 0; i < items.getsize(); ++i) {
			items[i]->handleEvent(e);
		}
		return false;
	}

	void draw(sf::RenderTarget& target) override {
		if (!visible) return;
		if (items.getsize() == 0) return;

		relayout(); 
		const sf::Vector2u ts = target.getSize();
		sf::View view = target.getView();
		view.setScissor(sf::FloatRect( { pos.x / ts.x, pos.y / ts.y }, { size.x / ts.x, size.y / ts.y }));
		const sf::View old = target.getView();
		target.setView(view);

		for (int i = 0; i < items.getsize(); ++i) {
			items[i]->draw(target);
		}

		target.setView(old);
	}

	void clear() {
		items.clear();
		offsetY = 0.f;
		contentH = 0.f;
	}
};