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
    Vec2 screen{ 1000.f, 700.f };
public:
    Scene() = default;
    virtual ~Scene() = default;

    void setScreen(Vec2 size) {
        screen = size;
        onResize(screen);
    }

    virtual void onResize(Vec2 size) {
        (void)size;
    }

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

	void setScreen(Vec2 size) {
		for (int i = 0; i < scenes.getsize(); ++i) scenes[i]->setScreen(size);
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
	int phraseIndex = 0;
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
		  startSessionButton("start a session", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  backgroundButton("change a background", Vec2(0.f, 0.f), Vec2(0.f, 0.f)) {

		banner.setTitle("get things done");

		todayPanel.setTitle("today");
		todayPanel.setAccent(Color(247, 215, 222));

		quickPanel.setTitle("quick access");
		quickPanel.setAccent(Color(239, 228, 206));

		addWidget(&banner);
		addWidget(&todayPanel);
		addWidget(&quickPanel);
		addWidget(&dayRing);
		addWidget(&startSessionButton);
		addWidget(&backgroundButton);
	}

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		banner.setPosition(Vec2(L.dx(0.f), L.dy(0.f)));
		banner.setSize(Vec2(L.dx(1000.f), L.dy(210.f)));

		todayPanel.setPosition(Vec2(L.dx(40.f), L.dy(300.f)));
		todayPanel.setSize(Vec2(L.dx(560.f), L.dy(330.f)));

		quickPanel.setPosition(Vec2(L.dx(624.f), L.dy(300.f)));
		quickPanel.setSize(Vec2(L.dx(336.f), L.dy(330.f)));

		dayRing.setPosition(Vec2(L.dx(300.f), L.dy(400.f)));
		dayRing.setSize(Vec2(L.dx(150.f), L.dy(150.f)));

		startSessionButton.setPosition(Vec2(L.dx(664.f), L.dy(372.f)));
		startSessionButton.setSize(Vec2(L.dx(270.f), L.dy(38.f)));

		backgroundButton.setPosition(Vec2(L.dx(664.f), L.dy(420.f)));
		backgroundButton.setSize(Vec2(L.dx(270.f), L.dy(38.f)));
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
		streakText = std::to_string(streak) + (streak == 1 ? " day in a row" : " days in a row");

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

		Layout L;
		L.setSize(screen.x, screen.y);

		drawText(target, display, todayText, Vec2(L.dx(64.f), L.dy(360.f)), (int)L.fontsize(26.f), sf::Color(74, 59, 51));
		drawText(target, body, "tasks with deadline today", Vec2(L.dx(64.f), L.dy(396.f)), (int)L.fontsize(13.f), sf::Color(138, 126, 116));

		drawText(target, display, streakText, Vec2(L.dx(64.f), L.dy(470.f)), (int)L.fontsize(22.f), sf::Color(74, 59, 51));
		drawText(target, body, phrases[phraseIndex], Vec2(L.dx(64.f), L.dy(502.f)), (int)L.fontsize(13.f), sf::Color(138, 126, 116));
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
		  addTaskButton("+ task", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  addSubtaskButton("+ subtask", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  addCategoryButton("+", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  removeCategoryButton("-", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  renameCategoryButton("=", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  upButton("^", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  downButton("v", Vec2(0.f, 0.f), Vec2(0.f, 0.f)) {

		leftPanel.setTitle("categories");
		leftPanel.setAccent(Color(221, 237, 228));

		rightPanel.setTitle("tasks");
		rightPanel.setAccent(Color(247, 215, 222));

		categories.setDatabase(&database);
		table.setService(&taskService);
		titleInput.setPlaceholder("name of the category or task");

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

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		leftPanel.setPosition(Vec2(L.dx(40.f), L.dy(40.f)));
		leftPanel.setSize(Vec2(L.dx(250.f), L.dy(600.f)));

		rightPanel.setPosition(Vec2(L.dx(300.f), L.dy(40.f)));
		rightPanel.setSize(Vec2(L.dx(640.f), L.dy(600.f)));

		categories.setPosition(Vec2(L.dx(52.f), L.dy(96.f)));
		categories.setSize(Vec2(L.dx(226.f), L.dy(340.f)));

		ring.setPosition(Vec2(L.dx(60.f), L.dy(450.f)));
		ring.setSize(Vec2(L.dx(64.f), L.dy(64.f)));

		table.setPosition(Vec2(L.dx(316.f), L.dy(96.f)));
		table.setSize(Vec2(L.dx(608.f), L.dy(420.f)));

		titleInput.setPosition(Vec2(L.dx(316.f), L.dy(540.f)));
		titleInput.setSize(Vec2(L.dx(460.f), L.dy(32.f)));

		addTaskButton.setPosition(Vec2(L.dx(316.f), L.dy(588.f)));
		addTaskButton.setSize(Vec2(L.dx(150.f), L.dy(32.f)));

		addSubtaskButton.setPosition(Vec2(L.dx(476.f), L.dy(588.f)));
		addSubtaskButton.setSize(Vec2(L.dx(150.f), L.dy(32.f)));

		addCategoryButton.setPosition(Vec2(L.dx(52.f), L.dy(530.f)));
		addCategoryButton.setSize(Vec2(L.dx(42.f), L.dy(26.f)));
		removeCategoryButton.setPosition(Vec2(L.dx(98.f), L.dy(530.f)));
		removeCategoryButton.setSize(Vec2(L.dx(42.f), L.dy(26.f)));
		renameCategoryButton.setPosition(Vec2(L.dx(144.f), L.dy(530.f)));
		renameCategoryButton.setSize(Vec2(L.dx(42.f), L.dy(26.f)));
		upButton.setPosition(Vec2(L.dx(190.f), L.dy(530.f)));
		upButton.setSize(Vec2(L.dx(42.f), L.dy(26.f)));
		downButton.setPosition(Vec2(L.dx(236.f), L.dy(530.f)));
		downButton.setSize(Vec2(L.dx(42.f), L.dy(26.f)));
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

		if (upButton.takeClick() && currentCategoryId != 0) {
			categoryService.moveUp(currentCategoryId);
			syncWithSelection();
		}
		if (downButton.takeClick() && currentCategoryId != 0) {
			categoryService.moveDown(currentCategoryId);
			syncWithSelection();
		}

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
		  startButton("start", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  pauseButton("pause", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  resetButton("reset", Vec2(0.f, 0.f), Vec2(0.f, 0.f)) {

		leftPanel.setTitle("Categories");
		leftPanel.setAccent(Color(221, 237, 228));

		middlePanel.setTitle("Tasks");
		middlePanel.setAccent(Color(239, 228, 206));

		rightPanel.setTitle("Session");
		rightPanel.setAccent(Color(247, 215, 222));

		categories.setDatabase(&database);
		table.setService(&taskService);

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

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		leftPanel.setPosition(Vec2(L.dx(40.f), L.dy(40.f)));
		leftPanel.setSize(Vec2(L.dx(200.f), L.dy(600.f)));

		middlePanel.setPosition(Vec2(L.dx(252.f), L.dy(40.f)));
		middlePanel.setSize(Vec2(L.dx(400.f), L.dy(600.f)));

		rightPanel.setPosition(Vec2(L.dx(664.f), L.dy(40.f)));
		rightPanel.setSize(Vec2(L.dx(296.f), L.dy(600.f)));

		categories.setPosition(Vec2(L.dx(52.f), L.dy(96.f)));
		categories.setSize(Vec2(L.dx(176.f), L.dy(520.f)));

		table.setPosition(Vec2(L.dx(268.f), L.dy(96.f)));
		table.setSize(Vec2(L.dx(368.f), L.dy(500.f)));

		ring.setPosition(Vec2(L.dx(740.f), L.dy(110.f)));
		ring.setSize(Vec2(L.dx(140.f), L.dy(140.f)));

		startButton.setPosition(Vec2(L.dx(676.f), L.dy(300.f)));
		startButton.setSize(Vec2(L.dx(130.f), L.dy(34.f)));

		pauseButton.setPosition(Vec2(L.dx(816.f), L.dy(300.f)));
		pauseButton.setSize(Vec2(L.dx(130.f), L.dy(34.f)));

		resetButton.setPosition(Vec2(L.dx(676.f), L.dy(344.f)));
		resetButton.setSize(Vec2(L.dx(270.f), L.dy(34.f)));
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

		Layout L;
		L.setSize(screen.x, screen.y);

		const int clockSize = (int)L.fontsize(30.f);
		const float clockWidth = textWidth(display, clockText, clockSize);
		drawText(target, display, clockText, Vec2(L.dx(810.f) - clockWidth * 0.5f, L.dy(232.f)), clockSize, sf::Color(74, 59, 51));

		const int smallSize = (int)L.fontsize(14.f);
		const float taskWidth = textWidth(body, taskText, smallSize);
		drawText(target, body, taskText, Vec2(L.dx(810.f) - taskWidth * 0.5f, L.dy(396.f)), smallSize, sf::Color(138, 126, 116));

		const float counterWidth = textWidth(body, counterText, smallSize);
		drawText(target, body, counterText, Vec2(L.dx(810.f) - counterWidth * 0.5f, L.dy(420.f)), smallSize, sf::Color(138, 126, 116));

		const char* stateText = "press start";
		if (sessionService.getTimer().getState() == TimerState::Work) stateText = "work";
		if (sessionService.getTimer().getState() == TimerState::Break) stateText = "break";
		if (sessionService.getTimer().getState() == TimerState::Paused) stateText = "pause";

		const int stateSize = (int)L.fontsize(16.f);
		const float stateWidth = textWidth(display, stateText, stateSize);
		drawText(target, display, stateText, Vec2(L.dx(810.f) - stateWidth * 0.5f, L.dy(452.f)), stateSize, sf::Color(74, 59, 51));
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

		Layout L;
		L.setSize(screen.x, screen.y);

		drawText(target, display, value, at, (int)L.fontsize(26.f), sf::Color(74, 59, 51));
		drawText(target, body, title, Vec2(at.x, at.y + L.dy(34.f)), (int)L.fontsize(12.f), sf::Color(138, 126, 116));
	}
public:
	StatsScene(Database& db): database(db), stats(db.sessions),
		  weekButton("week", Vec2(0.f, 0.f), Vec2(0.f, 0.f)),
		  monthButton("month", Vec2(0.f, 0.f), Vec2(0.f, 0.f)) {

		summaryPanel.setTitle("Summary");
		summaryPanel.setAccent(Color(221, 237, 228));

		chartPanel.setTitle("Activity");
		chartPanel.setAccent(Color(239, 228, 206));

		addWidget(&summaryPanel);
		addWidget(&chartPanel);
		addWidget(&chart);
		addWidget(&weekButton);
		addWidget(&monthButton);
	}

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		summaryPanel.setPosition(Vec2(L.dx(40.f), L.dy(40.f)));
		summaryPanel.setSize(Vec2(L.dx(890.f), L.dy(150.f)));

		chartPanel.setPosition(Vec2(L.dx(40.f), L.dy(206.f)));
		chartPanel.setSize(Vec2(L.dx(890.f), L.dy(434.f)));

		weekButton.setPosition(Vec2(L.dx(640.f), L.dy(254.f)));
		weekButton.setSize(Vec2(L.dx(120.f), L.dy(30.f)));

		monthButton.setPosition(Vec2(L.dx(770.f), L.dy(254.f)));
		monthButton.setSize(Vec2(L.dx(120.f), L.dy(30.f)));

		chart.setPosition(Vec2(L.dx(64.f), L.dy(290.f)));
		chart.setSize(Vec2(L.dx(840.f), L.dy(300.f)));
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

		Layout L;
		L.setSize(screen.x, screen.y);

		drawStat(target, Vec2(L.dx(64.f), L.dy(96.f)), "total", totalText);
		drawStat(target, Vec2(L.dx(284.f), L.dy(96.f)), "best day", bestText);
		drawStat(target, Vec2(L.dx(584.f), L.dy(96.f)), "the longest", longestText);
		drawStat(target, Vec2(L.dx(784.f), L.dy(96.f)), "days in a row", streakText);
	}

	std::string name() const override { return "StatsScene"; }
};
