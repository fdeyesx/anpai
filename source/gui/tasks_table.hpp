#pragma once
#include <string>
#include "widget.hpp"
#include "crud/tasks_service.hpp"

class TaskTable : public widget {
private:
    struct Row {
		Task* task = nullptr;
		int depth = 0;
	};

    TaskService* service;
    Category* category;
    Array<Row> rows;

    float rowHeight = 28.f;
    int hovered = -1;
    int selectedId = -1;

    static sf::Color priorityColor(Priority p) {
		if (p == high) return sf::Color(217, 138, 146);
		if (p == medium) return sf::Color(227, 197, 138);
		return sf::Color(157, 191, 168);
	}

    template <typename T>
    void collect(T*node, int depth){
        if (node == nullptr) return;

        if (node->value.id() != 0) {
			Row row;
			row.task = &(node->value);
			row.depth = depth;
			rows.push_back(row);
		}

        for (int i = 0; i < node->children.getsize(); ++i) {
			collect(node->children[i].get(), depth + 1);
		}
    }

    static std::string deadlineText(Task& task) {
		Date d = task.getDeadline();
		if (d.year == 2026 && d.month == 1 && d.day == 1) return "";

		std::string result;
		if (d.day < 10) result += "0";
		result += std::to_string(d.day) + ".";
		if (d.month < 10) result += "0";
		result += std::to_string(d.month);
		return result;
	}

    void drawCheckBox(sf::RenderTarget& target, Vec2 at, bool done, bool isHovered){
        sf::RectangleShape box(sf::Vector2f(15.f, 15.f));
		box.setPosition(sf::Vector2f(at.x, at.y));
		box.setFillColor(done ? sf::Color(247, 215, 222) : sf::Color(255, 255, 255));
		box.setOutlineThickness(1.f);
		box.setOutlineColor(isHovered ? sf::Color(217, 138, 146) : sf::Color(200, 192, 184));
		target.draw(box);

        if (done) {
			sf::RectangleShape tick(sf::Vector2f(8.f, 2.f));
			tick.setPosition(sf::Vector2f(at.x + 3.5f, at.y + 7.f));
			tick.setFillColor(sf::Color(74, 59, 51));
			target.draw(tick);
		}
    }

    int rowAt(Vec2 point) {
		if (category == nullptr) return -1;
		if (point.x < pos.x || point.x > pos.x + size.x) return -1;

		const float first = pos.y + 44.f;
		if (point.y < first) return -1;

		int index = static_cast<int>((point.y - first) / rowHeight);
		if (index < 0 || index >= rows.getsize()) return -1;
		return index;
	}
public:
    TaskTable() = default;
	~TaskTable() {}

	void setService(TaskService* s) { service = s; }
    void setCategory(Category* c) {
		category = c;
        selectedId = -1;
		rebuild();
	}

    int getSelectedId() const { return selectedId; }

	void select(int id) { selectedId = id; }

    Task* selectedTask() {
		for (int i = 0; i < rows.getsize(); ++i) {
			if (rows[i].task->id() == selectedId) return rows[i].task;
		}
		return nullptr;
	}

    void rebuild(){
        rows.clear();
        hovered = -1;
        if (category == nullptr) return;

        auto* root = category->tasks.getRoot();
		if (root == nullptr) return;
        if(root->value.id()==0){
            for (int i = 0; i < root->children.getsize(); ++i) {
				collect(root->children[i].get(), 0);
			}
        } else collect(root,0);
    }

    void draw(sf::RenderTarget& target) override {
        if(!visible) return;

        sf::Font& body = Fonts::getFont(Body);
		sf::Font& display = Fonts::getFont(Display);

        if(category == nullptr){
            drawText(target, body, "without category", Vec2(pos.x, pos.y), 15, sf::Color(138, 126, 116));
            return;
        }

        drawText(target, display, category->name, Vec2(pos.x, pos.y), 20, sf::Color(74, 59, 51));

        std::string progress = std::to_string(category->doneTasks()) + " / " + std::to_string(category->totalTasks());
		drawText(target, body, progress, Vec2(pos.x + size.x - 70.f, pos.y + 4.f), 14, sf::Color(138, 126, 116));

        const float headY = pos.y + 26.f;
        drawText(target, body, "tasks", Vec2(pos.x + 22.f, headY), 12, sf::Color(182, 172, 163));
		drawText(target, body, "deadline", Vec2(pos.x + size.x - 60.f, headY), 12, sf::Color(182, 172, 163));
        
        float y = pos.y + 44.f;
        for (int i = 0; i < rows.getsize(); i++){
            Row& row = rows[i];

            const float x = pos.x + row.depth * 22.f;
			const bool isSelected = (row.task->id() == selectedId);

			if (isSelected || i == hovered) {
				sf::RectangleShape hl(sf::Vector2f(size.x - 4.f, rowHeight - 4.f));
				hl.setPosition(sf::Vector2f(pos.x, y - 2.f));
				hl.setFillColor(isSelected ? sf::Color(247, 215, 222, 90) : sf::Color(240, 236, 230, 70));
				target.draw(hl);
			}

            drawCheckBox(target, Vec2(x, y + 5.f), row.task->isDone(), i == hovered);

            sf::CircleShape dot(3.5f);
			dot.setPosition(sf::Vector2f(x + 38.f, y + 9.f));
			dot.setFillColor(row.task->isDone() ? sf::Color(182, 172, 163) : priorityColor(row.task->getPriority()));
			target.draw(dot);
            
            sf::Color textColor = row.task->isDone() ? sf::Color(182, 172, 163) : sf::Color(74, 59, 51);
			drawText(target, body, row.task->getTitle(), Vec2(x + 50.f, y), 15, textColor);
            
            if (row.task->isDone()) {
				sf::RectangleShape line(sf::Vector2f(90.f, 1.f));
				line.setPosition(sf::Vector2f(x + 50.f, y + 10.f));
				line.setFillColor(sf::Color(182, 172, 163));
				target.draw(line);
			}
            
            drawText(target, body, deadlineText(*row.task), Vec2(pos.x + size.x - 60.f, y), 14, row.task->isOverdue() ? sf::Color(217, 138, 146) : sf::Color(138, 126, 116));

			y += rowHeight;
        }

        if(rows.getsize() == 0)
            drawText(target, body, "no tasks yet", Vec2(pos.x + 20.f, pos.y + 50.f), 15, sf::Color(182, 172, 163));
    }

    bool handleEvent(const Event& e) override {
		if (e.type == MouseMoved) {
			hovered = contains(e.mouse) ? rowAt(e.mouse) : -1;
			return false;
		}
		if (e.type == MousePressed && e.button == MouseButton::Left) {
			const int index = rowAt(e.mouse);
			if (index < 0) return false;

			Row& row = rows[index];
			selectedId = row.task->id();

			const float x = pos.x + row.depth * 22.f;
			const bool onCheckBox = (e.mouse.x >= x - 2.f && e.mouse.x <= x + 18.f);
			if (onCheckBox && service != nullptr) {
				service->toggleDone(row.task->id());
				rebuild();
			}
			return true;
		}
		return false;
	}
};

class CategoryListView : public widget {
private:
	Database* database = nullptr;
	int selectedId = 0;
	int hovered = -1;
	float rowHeight = 46.f;

	int rowAt(Vec2 point) {
		if (database == nullptr || !contains(point)) return -1;
		int index = static_cast<int>((point.y - pos.y) / rowHeight);
		if (index < 0 || index >= database->categories.getsize()) return -1;
		return index;
	}

public:
	CategoryListView() = default;
	~CategoryListView() {}

	void setDatabase(Database* db) { database = db; }
	int getSelectedId() const { return selectedId; }
	void setSelectedId(int id) { selectedId = id; }

	void draw(sf::RenderTarget& target) override {
		if (!visible || database == nullptr) return;

		sf::Font& body = Fonts::getFont(Body);
		sf::Font& display = Fonts::getFont(Display);

		float y = pos.y;
		int index = 0;

		for (Listiterator<Category> it = database->categories.begin(); it != database->categories.end_it(); ++it, ++index) {
			Category& cat = *it;
			const bool isSelected = (cat.id == selectedId);

			if (isSelected || index == hovered) {
				sf::RectangleShape hl(sf::Vector2f(size.x, rowHeight - 6.f));
				hl.setPosition(sf::Vector2f(pos.x, y));
				hl.setFillColor(isSelected ? sf::Color(247, 215, 222, 110) : sf::Color(240, 236, 230, 90));
				target.draw(hl);
			}

			drawText(target, display, cat.name, Vec2(pos.x + 10.f, y + 4.f), 16, sf::Color(74, 59, 51));

			std::string counter = std::to_string(cat.doneTasks()) + "/" + std::to_string(cat.totalTasks());
			drawText(target, body, counter, Vec2(pos.x + size.x - 46.f, y + 6.f), 13, sf::Color(138, 126, 116));

			const float barW = size.x - 20.f;
			sf::RectangleShape back(sf::Vector2f(barW, 4.f));
			back.setPosition(sf::Vector2f(pos.x + 10.f, y + 28.f));
			back.setFillColor(sf::Color(240, 236, 230));
			target.draw(back);

			sf::RectangleShape fill(sf::Vector2f(barW * static_cast<float>(cat.progres()), 4.f));
			fill.setPosition(sf::Vector2f(pos.x + 10.f, y + 28.f));
			fill.setFillColor(sf::Color(217, 138, 146));
			target.draw(fill);

			y += rowHeight;
		}

		if (database->categories.getsize() == 0) 
			drawText(target, body, "no categories", Vec2(pos.x + 10.f, pos.y + 6.f), 14, sf::Color(182, 172, 163));
	}

	bool handleEvent(const Event& e) override {
		if (e.type == MouseMoved) hovered = rowAt(e.mouse);

		else if (e.type == MousePressed && e.button == MouseButton::Left) {
			const int index = rowAt(e.mouse);
			if (index < 0) return false;

			int current = 0;
			for (Listiterator<Category> it = database->categories.begin(); it != database->categories.end_it(); ++it, ++current) {
				if (current == index) {
					selectedId = (*it).id;
					return true;
				}
			}
		}
		return false;
	}
};