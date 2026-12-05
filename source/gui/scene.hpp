#pragma once
#include "common/vector.hpp"
#include "common/list.hpp"
#include "widget.hpp"
#include "render/render.hpp"
#include "crud/tasks_service.hpp"
#include "gui/tasks_table.hpp"
#include "gui/text_field.hpp" 
#include "crud/session_service.hpp"
#include "database/stats.hpp"

#define BGC 3
#define PC 4

class Scene {
protected:
    Array<widget*> widgets;
public:
    Scene() = default;
    virtual ~Scene() = default;

    virtual void handleEvent(const Event& e) = 0;
    virtual void update(float dt) = 0;
    virtual void draw(sf::RenderTarget& target) = 0; 

    virtual void onEnter() = 0;
    virtual void onExit() = 0;
    virtual std::string name() const = 0;

    void addWidget(widget* w) {
        widgets.push_back(w);
    }

    int widgetCount() const {
        return widgets.getsize();
    }
};

class SceneManager {
private:
	Array<Scene*> scenes;
	int active = -1;
public:
	SceneManager() = default;
	~SceneManager() {}

	void addScene(Scene* scene) {
		scenes.push_back(scene);
		if (active < 0) { active = 0; scenes[0]->onEnter(); }
	}

	int count() const { return scenes.getsize(); }
	int activeIndex() const { return active; }

	Scene* currentScene() {
		if (active < 0 || active >= scenes.getsize()) return nullptr;
		return scenes[active];
	}

	void switchTo(int index) {
		if (index < 0 || index >= scenes.getsize()) return;
		if (index == active) return;
		if (Scene* previous = currentScene()) previous->onExit();
		active = index;
		scenes[active]->onEnter();
	}

	void handleEvent(const Event& e) { 
        if (Scene* s = currentScene()) s->handleEvent(e); 
    }

	void update(float dt) { 
        if (Scene* s = currentScene()) s->update(dt); 
    }

	void draw(sf::RenderTarget& t) { 
        if (Scene* s = currentScene()) s->draw(t); 
    }
};

class MainScene : public Scene {
private:
	Database& database;
	Stats stats;

	BackgroundBanner banner;
	Panel todayPanel;
	Panel quickPanel;
	ProgressRing dayRing;

	PillButton startSessionButton;
	PillButton backgroundButton;

	std::string streakText = "0 days in a row";
	std::string todayText = "0 / 0";
	NavigationBar* rail = nullptr;

	bool startRequested = false;
	const char* backgrounds[BGC] = {
		"assets/cgs/bg1.jpg",
		"assets/cgs/bg2.jpg",
		"assets/cgs/bg3.jpg"
	};
	int backgroundIndex = 0;

	const char* phrases[PC] = {
		"keep going!",
		"dont give up",
		"stay focused",
		"dont skip days"
	};
	int   phraseIndex = 0;
	float phraseTimer = 0.f;
	float phraseInterval = 7.f;

	void shufflePhrase() {
		int next = phraseIndex;
		while (next == phraseIndex) next = std::rand() % PC;
		phraseIndex = next;
	}

	void applyBackground() { banner.loadImage(backgrounds[backgroundIndex]); }
public:
	MainScene(Database& db)
		: database(db), stats(db.sessions),
		  startSessionButton("start a session", Vec2(664.f, 372.f), Vec2(270.f, 38.f)),
		  backgroundButton("change a background", Vec2(664.f, 420.f), Vec2(270.f, 38.f)) {

		banner.setPosition(Vec2(0.f, 0.f));
		banner.setSize(Vec2(1000.f, 210.f));
		banner.setTitle("get things done");

		todayPanel.setTitle("today");
		todayPanel.setAccent(Color(247, 215, 222));
		todayPanel.setPosition(Vec2(40.f, 300.f));
		todayPanel.setSize(Vec2(560.f, 330.f));

		quickPanel.setTitle("quick access");
		quickPanel.setAccent(Color(239, 228, 206));
		quickPanel.setPosition(Vec2(624.f, 300.f));
		quickPanel.setSize(Vec2(336.f, 330.f));

		dayRing.setPosition(Vec2(300.f, 400.f));
		dayRing.setSize(Vec2(150.f, 150.f));

		addWidget(&banner);
		addWidget(&todayPanel);
		addWidget(&quickPanel);
		addWidget(&dayRing);
		addWidget(&startSessionButton);
		addWidget(&backgroundButton);
	}

    void onEnter() override { 
		std::cout << "Entered Main Menu\n"; 
		applyBackground();
		shufflePhrase();
		phraseTimer = 0.f;
	}
    void onExit() override { std::cout << "Left Main Menu\n"; }

    void handleEvent(const Event& e) override {
        for (int i = 0; i < widgets.getsize(); ++i) {
            widgets[i]->handleEvent(e);
        }
    }

    void update(float dt) override {
		phraseTimer += dt;
		if (phraseTimer >= phraseInterval) {
			phraseTimer = 0.f;
			shufflePhrase();
		}

		if (startSessionButton.takeClick()) startRequested = true;

		if (backgroundButton.takeClick()) {
			backgroundIndex = (backgroundIndex + 1) % BGC;
			applyBackground();
		}

		const Date today = todayDate();
		int total = 0;
		int done = 0;
		
		for (Listiterator<Category> it = database.categories.begin(); it != database.categories.end_it(); ++it) {
			(*it).tasks.getDueStats(today, total, done);
		}

		dayRing.setRatio(total > 0 ? static_cast<double>(done) / total : 0.0);
		todayText = std::to_string(done) + " / " + std::to_string(total);

		const int streak = stats.streakDays();
		streakText = std::to_string(streak) + (streak == 1 ? " day in a row" : "days in a row");

		if (startRequested) {
            startRequested = false;
            if (rail) rail->setSelected(2);
        }
	}

    void draw(sf::RenderTarget& target) override {
        target.clear(sf::Color(251, 249, 246));

        for (int i = 0; i < widgets.getsize(); ++i) {
            widgets[i]->draw(target);
        }

		sf::Font& display = Fonts::getFont(Display);
		sf::Font& body = Fonts::getFont(Body);

		drawText(target, display, todayText, Vec2(64.f, 360.f), 26, sf::Color(74, 59, 51));
		drawText(target, body, "tasks with deadline today", Vec2(64.f, 396.f), 13, sf::Color(138, 126, 116));

		drawText(target, display, streakText, Vec2(64.f, 470.f), 22, sf::Color(74, 59, 51));
		drawText(target, body, phrases[phraseIndex], Vec2(64.f, 502.f), 13, sf::Color(138, 126, 116));
    }

    std::string name() const override { return "MainScene"; }

	void setRail(NavigationBar* r) { rail = r; }
};

class TasksScene : public Scene {
private:
    Database& database;
	TaskService taskService;
	CategoryService categoryService;
	TaskTable table;
    
	Panel leftPanel;
	Panel rightPanel;

	CategoryListView categories;
	ProgressRing ring;
	TextField titleInput;
	PillButton addTaskButton;
	PillButton addSubtaskButton;
	PillButton addCategoryButton;
	PillButton removeCategoryButton;
	PillButton renameCategoryButton;
	PillButton upButton;
	PillButton downButton;

	int currentCategoryId = 0;

    void pickFirstCategory() {
		Listiterator<Category> it = database.categories.begin();
		currentCategoryId = (it != database.categories.end_it()) ? (*it).id : 0;
	}

	void syncWithSelection() {
		table.setCategory(categoryService.find(currentCategoryId));
		categories.setSelectedId(currentCategoryId);
	}
public:
    TasksScene(Database& db)
		: database(db), taskService(db), categoryService(db),
		  addTaskButton("+ task", Vec2(316.f, 588.f), Vec2(150.f, 32.f)),
		  addSubtaskButton("+ subtask", Vec2(476.f, 588.f), Vec2(150.f, 32.f)),
		  addCategoryButton("+", Vec2(52.f, 530.f), Vec2(42.f, 26.f)),
		  removeCategoryButton("-", Vec2(98.f, 530.f), Vec2(42.f, 26.f)),
		  renameCategoryButton("=", Vec2(144.f, 530.f), Vec2(42.f, 26.f)),
		  upButton("^", Vec2(190.f, 530.f), Vec2(42.f, 26.f)),
		  downButton("v", Vec2(236.f, 530.f), Vec2(42.f, 26.f)) {

		leftPanel.setTitle("categories");
		leftPanel.setAccent(Color(221, 237, 228));
		leftPanel.setPosition(Vec2(40.f, 40.f));
		leftPanel.setSize(Vec2(250.f, 600.f));

		rightPanel.setTitle("tasks");
		rightPanel.setAccent(Color(247, 215, 222));
		rightPanel.setPosition(Vec2(300.f, 40.f));
		rightPanel.setSize(Vec2(640.f, 600.f));

		categories.setDatabase(&database);
		categories.setPosition(Vec2(52.f, 96.f));
		categories.setSize(Vec2(226.f, 340.f));

		ring.setPosition(Vec2(60.f, 450.f));
		ring.setSize(Vec2(64.f, 64.f));

		table.setService(&taskService);
		table.setPosition(Vec2(316.f, 96.f));
		table.setSize(Vec2(608.f, 420.f));

		titleInput.setPlaceholder("name of the category or task");
		titleInput.setPosition(Vec2(316.f, 540.f));
		titleInput.setSize(Vec2(460.f, 32.f));

		addWidget(&leftPanel);
		addWidget(&rightPanel);
		addWidget(&categories);
		addWidget(&ring);
		addWidget(&table);
		addWidget(&titleInput);
		addWidget(&addTaskButton);
		addWidget(&addSubtaskButton);
		addWidget(&addCategoryButton);
		addWidget(&removeCategoryButton);
		addWidget(&renameCategoryButton);
		addWidget(&upButton);
		addWidget(&downButton);
	}

	void onEnter() override { 
        std::cout << "Entered TasksScene\n"; 
        int flag = 0;
        if (currentCategoryId == 0) {
			for (Listiterator<Category> it = database.categories.begin(); it != database.categories.end_it() && flag == 0; ++it) {
				currentCategoryId = (*it).id;
				flag++;
			}
		}
		table.setCategory(categoryService.find(currentCategoryId));
    }

	void onExit() override { std::cout << "Left TasksScene\n"; }

	void handleEvent(const Event& e) override {
		for (int i = 0; i < widgets.getsize(); ++i) widgets[i]->handleEvent(e);
	}

	void update(float dt) override {
        (void)dt;

		if (categories.getSelectedId() != currentCategoryId && categories.getSelectedId() != 0) {
			currentCategoryId = categories.getSelectedId();
			syncWithSelection();
		}

		const bool addTaskClicked = addTaskButton.takeClick();
		const bool enterPressed = titleInput.takeSubmit();
		if ((addTaskClicked || enterPressed) && currentCategoryId != 0 && !titleInput.getText().empty()) {
			Date noDeadline;
			try {
				taskService.addTask(currentCategoryId, titleInput.getText(), medium, noDeadline);
				titleInput.clear();
				syncWithSelection();
			}
			catch (const errors& e) { std::cout << "add task: " << e.msg() << "\n"; }
		}

		if (addSubtaskButton.takeClick()) {
			Task* parent = table.selectedTask();
			if (parent != nullptr && !titleInput.getText().empty()) {
				try {
					taskService.addSubtask(parent->id(), titleInput.getText());
					titleInput.clear();
					syncWithSelection();
				}
				catch (const errors& e) { std::cout << "add subtask: " << e.msg() << "\n"; }
			}
		}

		if (addCategoryButton.takeClick() && !titleInput.getText().empty()) {
			Category& created = categoryService.addCategory(titleInput.getText());
			currentCategoryId = created.id;
			titleInput.clear();
			syncWithSelection();
		}

		if (removeCategoryButton.takeClick() && currentCategoryId != 0) {
			categoryService.removeCategory(currentCategoryId);
			pickFirstCategory();
			syncWithSelection();
		}

		if (renameCategoryButton.takeClick() && currentCategoryId != 0 && !titleInput.getText().empty()) {
			categoryService.renameCategory(currentCategoryId, titleInput.getText());
			titleInput.clear();
		}

		if (upButton.takeClick() && currentCategoryId != 0) categoryService.moveUp(currentCategoryId);
		if (downButton.takeClick() && currentCategoryId != 0) categoryService.moveDown(currentCategoryId);

		Category* current = categoryService.find(currentCategoryId);
		ring.setRatio(current != nullptr ? current->progres() : 0.0);
    }

	void draw(sf::RenderTarget& target) override {
		target.clear(sf::Color(28, 32, 40));
		for (int i = 0; i < widgets.getsize(); ++i) 
            widgets[i]->draw(target);
	}

	std::string name() const override { return "TasksScene"; }
};

class SessionScene : public Scene {
private:
	Database& database;
	TaskService taskService;
	CategoryService categoryService;
	SessionService sessionService;

	Panel leftPanel;
	Panel middlePanel;
	Panel rightPanel;

	CategoryListView categories;
	TaskTable table;
	ProgressRing ring;

	PillButton startButton;
	PillButton pauseButton;
	PillButton resetButton;

	std::string clockText = "00:00";
	std::string taskText = "no chosen task";
	std::string counterText = "Pomodoro: 0";

	int currentCategoryId = 0;

	void pickFirstCategory() {
		Listiterator<Category> it = database.categories.begin();
		currentCategoryId = (it != database.categories.end_it()) ? (*it).id : 0;
	}

	void syncWithSelection() {
		table.setCategory(categoryService.find(currentCategoryId));
		categories.setSelectedId(currentCategoryId);
	}
public:
	SessionScene(Database& db)
		: database(db), taskService(db), categoryService(db), sessionService(db),
		  startButton("start", Vec2(676.f, 300.f), Vec2(130.f, 34.f)),
		  pauseButton("pause", Vec2(816.f, 300.f), Vec2(130.f, 34.f)),
		  resetButton("reset", Vec2(676.f, 344.f), Vec2(270.f, 34.f)) {

		leftPanel.setTitle("Categories");
		leftPanel.setAccent(Color(221, 237, 228));
		leftPanel.setPosition(Vec2(40.f, 40.f));
		leftPanel.setSize(Vec2(200.f, 600.f));

		middlePanel.setTitle("Tasks");
		middlePanel.setAccent(Color(239, 228, 206));
		middlePanel.setPosition(Vec2(252.f, 40.f));
		middlePanel.setSize(Vec2(400.f, 600.f));

		rightPanel.setTitle("Session");
		rightPanel.setAccent(Color(247, 215, 222));
		rightPanel.setPosition(Vec2(664.f, 40.f));
		rightPanel.setSize(Vec2(296.f, 600.f));

		categories.setDatabase(&database);
		categories.setPosition(Vec2(52.f, 96.f));
		categories.setSize(Vec2(176.f, 520.f));

		table.setService(&taskService);
		table.setPosition(Vec2(268.f, 96.f));
		table.setSize(Vec2(368.f, 500.f));

		ring.setPosition(Vec2(740.f, 110.f));
		ring.setSize(Vec2(140.f, 140.f));

		addWidget(&leftPanel);
		addWidget(&middlePanel);
		addWidget(&rightPanel);
		addWidget(&categories);
		addWidget(&table);
		addWidget(&ring);
		addWidget(&startButton);
		addWidget(&pauseButton);
		addWidget(&resetButton);
	}

	void onEnter() override {
		std::cout << "Entered SessionScene\n";
		sessionService.getTimer().applySettings(database.settings);
		if (currentCategoryId == 0) pickFirstCategory();
		syncWithSelection();
	}

	void onExit() override { std::cout << "Left SessionScene\n"; }

	void handleEvent(const Event& e) override {
		for (int i = 0; i < widgets.getsize(); ++i) widgets[i]->handleEvent(e);
	}

	void update(float dt) override{
		if (categories.getSelectedId() != currentCategoryId && categories.getSelectedId() != 0) {
			currentCategoryId = categories.getSelectedId();
			syncWithSelection();
		}

		if (startButton.takeClick()) sessionService.start();
		if (pauseButton.takeClick()) sessionService.pause();
		if (resetButton.takeClick()) sessionService.reset();

		if (Task* selected = table.selectedTask()) {
			sessionService.setTaskId(selected->id());
			taskText = selected->getTitle();
		}
		else {
			taskText = "no task's chosen";
		}

		sessionService.update(dt);

		PomodoroTimer& timer = sessionService.getTimer();
		clockText = timer.clock();
		counterText = "Pomodoro: " + std::to_string(timer.completedWorkSessions());
		ring.setRatio(timer.progress());
	}

	void draw(sf::RenderTarget& target) override {
		target.clear(sf::Color(251, 249, 246));

		for (int i = 0; i < widgets.getsize(); ++i) widgets[i]->draw(target);

		sf::Font& display = Fonts::getFont(Display);
		sf::Font& body = Fonts::getFont(Body);

		const float clockWidth = textWidth(display, clockText, 30);
		drawText(target, display, clockText, Vec2(810.f - clockWidth * 0.5f, 232.f), 30, sf::Color(74, 59, 51));

		const float taskWidth = textWidth(body, taskText, 14);
		drawText(target, body, taskText, Vec2(810.f - taskWidth * 0.5f, 396.f), 14, sf::Color(138, 126, 116));

		const float counterWidth = textWidth(body, counterText, 14);
		drawText(target, body, counterText, Vec2(810.f - counterWidth * 0.5f, 420.f), 14, sf::Color(138, 126, 116));

		const char* stateText = "press start";
		if (sessionService.getTimer().getState() == TimerState::Work) stateText = "work";
		if (sessionService.getTimer().getState() == TimerState::Break) stateText = "break";
		if (sessionService.getTimer().getState() == TimerState::Paused) stateText = "pause";

		const float stateWidth = textWidth(display, stateText, 16);
		drawText(target, display, stateText, Vec2(810.f - stateWidth * 0.5f, 452.f), 16, sf::Color(74, 59, 51));
	}

	std::string name() const override { return "SessionScene"; }
};

class StatsScene : public Scene{
private:
	Database& database;
	Stats stats;
	
	Panel summaryPanel;
	Panel chartPanel;
	BarChart chart;
	PillButton weekButton;
	PillButton monthButton;

	Period period = Period::Week;

	void updateChart(){
		Array<StatPoint> points = stats.series(period);

		Array<double> values;
		Array<std::string> labels;

		for (int i = 0; i<points.getsize(); i++){
			values.push_back((double)(points[i].minutes));
			labels.push_back(points[i].label);
		}

		chart.setData(values, labels);
		chart.setShowLabels(period == Period::Week);
	}

	void drawStat(sf::RenderTarget& target, Vec2 at, const std::string& title, const std::string& value) {
		sf::Font& display = Fonts::getFont(Display);
		sf::Font& body = Fonts::getFont(Body);

		drawText(target, display, value, at, 26, sf::Color(74, 59, 51));
		drawText(target, body, title, Vec2(at.x, at.y + 34.f), 12, sf::Color(138, 126, 116));
	}
public:
	StatsScene(Database& db): database(db), stats(db.sessions),
		  weekButton("week", Vec2(640.f, 254.f), Vec2(120.f, 30.f)),
		  monthButton("month", Vec2(770.f, 254.f), Vec2(120.f, 30.f)) {

		summaryPanel.setTitle("Summary");
		summaryPanel.setAccent(Color(221, 237, 228));
		summaryPanel.setPosition(Vec2(40.f, 40.f));
		summaryPanel.setSize(Vec2(890.f, 150.f));

		chartPanel.setTitle("Activity");
		chartPanel.setAccent(Color(239, 228, 206));
		chartPanel.setPosition(Vec2(40.f, 206.f));
		chartPanel.setSize(Vec2(890.f, 434.f));

		addWidget(&summaryPanel);
		addWidget(&chartPanel);
		addWidget(&weekButton);
		addWidget(&monthButton);
	}

	void onEnter() override { 
		std::cout << "Entered StatsScene\n"; 
		updateChart();
	}

	void onExit() override { std::cout << "Left StatsScene\n"; }

	void handleEvent(const Event& e) override {
		for (int i = 0; i < widgets.getsize(); ++i) widgets[i]->handleEvent(e);
	}

	void update(float dt) override {
		if (weekButton.takeClick()) { 
			period = Period::Week; 
			updateChart(); 
		}
		if (monthButton.takeClick()) { 
			period = Period::Month; 
			updateChart(); 
		}
	}

	void draw(sf::RenderTarget& target) override {
		target.clear(sf::Color(251, 249, 246));
		for (int i = 0; i < widgets.getsize(); ++i) widgets[i]->draw(target);

		const int total = stats.totalMinutes();
		Stats::DayResult best = stats.bestDay();

		const std::string totalText = std::to_string(total / 60) + "h " + std::to_string(total % 60) + "m";
		const std::string bestText = (best.minutes > 0) ? (dateText(best.day) + " (" + std::to_string(best.minutes) + "m)") : "-";

		const std::string longestText = std::to_string(stats.longestSession()) + " min";
		const std::string streakText = std::to_string(stats.streakDays()) + " d";

		drawStat(target, Vec2(64.f, 96.f), "total", totalText);
		drawStat(target, Vec2(284.f, 96.f), "best day", bestText);
		drawStat(target, Vec2(584.f, 96.f), "the longest", longestText);
		drawStat(target, Vec2(784.f, 96.f), "days in a row", streakText);
	}

	std::string name() const override { return "StatsScene"; }
};