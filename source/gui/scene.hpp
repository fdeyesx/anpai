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
#include <memory>
#include <sstream>

#define BGC 3
#define PC 4

class Scene {
protected:
    Array<std::unique_ptr<widget>> widgets;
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

    void addWidget(std::unique_ptr<widget> w) {
        widgets.push_back(std::move(w));
    }

    int widgetCount() const {
        return widgets.getsize();
    }
};

class SceneManager {
private:
	Array<std::unique_ptr<Scene>> scenes;
	int active = -1;
public:
	SceneManager() = default;
	~SceneManager() {}

	void addScene(std::unique_ptr<Scene> scene) {
		scenes.push_back(std::move(scene));
		if (active < 0) { active = 0; scenes[0]->onEnter(); }
	}

	int count() const { return scenes.getsize(); }
	int activeIndex() const { return active; }

	Scene* currentScene() {
		if (active < 0 || active >= scenes.getsize()) return nullptr;
		return scenes[active].get();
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

	BackgroundBanner* banner = nullptr;
    Panel* todayPanel = nullptr;
    Panel* quickPanel = nullptr;
    ProgressRing* dayRing = nullptr;
    PillButton* startSessionButton = nullptr;
    PillButton* backgroundButton = nullptr;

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

	void applyBackground() { banner->loadImage(backgrounds[backgroundIndex]); }
public:
	MainScene(Database& db)
		: database(db), stats(db.sessions) {
			auto bannerPtr = std::make_unique<BackgroundBanner>();
			banner = bannerPtr.get();
			banner->setTitle("get things done");
			addWidget(std::move(bannerPtr));

			auto todayPtr = std::make_unique<Panel>();
			todayPanel = todayPtr.get();
			todayPanel->setTitle("today");
			todayPanel->setAccent(Color(247, 215, 222));
			addWidget(std::move(todayPtr));

			auto quickPtr = std::make_unique<Panel>();
			quickPanel = quickPtr.get();
			quickPanel->setTitle("quick access");
			quickPanel->setAccent(Color(239, 228, 206));
			addWidget(std::move(quickPtr));

			auto ringPtr = std::make_unique<ProgressRing>();
			dayRing = ringPtr.get();
			addWidget(std::move(ringPtr));

			auto startBtnPtr = std::make_unique<PillButton>("start a session", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			startSessionButton = startBtnPtr.get();
			addWidget(std::move(startBtnPtr));

			auto bgBtnPtr = std::make_unique<PillButton>("change a background", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			backgroundButton = bgBtnPtr.get();
			addWidget(std::move(bgBtnPtr));

			backgroundButton->subscribe([this](const events::ClickEvent& e) {
				std::cout << "[click] background button at " << e.x << "," << e.y << std::endl;
				backgroundIndex = (backgroundIndex + 1) % BGC;
				applyBackground();
			});

			startSessionButton->subscribe([this](const events::ClickEvent&) {
				startRequested = true;
			});
	}

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		banner->setPosition(Vec2(L.dx(0.f), L.dy(0.f)));
		banner->setSize(Vec2(L.dx(1000.f), L.dy(210.f)));

		todayPanel->setPosition(Vec2(L.dx(40.f), L.dy(300.f)));
		todayPanel->setSize(Vec2(L.dx(560.f), L.dy(330.f)));

		quickPanel->setPosition(Vec2(L.dx(624.f), L.dy(300.f)));
		quickPanel->setSize(Vec2(L.dx(336.f), L.dy(330.f)));

		dayRing->setPosition(Vec2(L.dx(300.f), L.dy(400.f)));
		dayRing->setSize(Vec2(L.dx(150.f), L.dy(150.f)));

		startSessionButton->setPosition(Vec2(L.dx(664.f), L.dy(372.f)));
		startSessionButton->setSize(Vec2(L.dx(270.f), L.dy(38.f)));

		backgroundButton->setPosition(Vec2(L.dx(664.f), L.dy(420.f)));
		backgroundButton->setSize(Vec2(L.dx(270.f), L.dy(38.f)));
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

		const Date today = todayDate();
		int total = 0;
		int done = 0;
		
		for (Listiterator<Category> it = database.categories.begin(); it != database.categories.end_it(); ++it) {
			int t = 0, d = 0;
			(*it).tasks.getDueStats(today, total, done);
			total += t;
			done += d;
		}

		dayRing->setRatio(total > 0 ? static_cast<double>(done) / total : 0.0);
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
	TaskTable* table = nullptr;
    
    Panel* leftPanel = nullptr;
    Panel* rightPanel = nullptr;
    CategoryListView* categories = nullptr;
    ProgressRing* ring = nullptr;
    TextField* titleInput = nullptr;
    PillButton* addTaskButton = nullptr;
    PillButton* addSubtaskButton = nullptr;
    PillButton* addCategoryButton = nullptr;
    PillButton* removeCategoryButton = nullptr;
    PillButton* renameCategoryButton = nullptr;
    PillButton* upButton = nullptr;
    PillButton* downButton = nullptr;

	PillButton* priorityButton = nullptr;
	PillButton* deadlineButton = nullptr;
	PillButton* renameTaskButton = nullptr;
	PillButton* removeTaskButton = nullptr;
	PillButton* setDeadlineButton = nullptr;

	TextField* deadlineInput = nullptr;

	int lastShownTaskId = -1;
	int deadlineStep = 0;
	int currentCategoryId = 0;

    void pickFirstCategory() {
		Listiterator<Category> it = database.categories.begin();
		currentCategoryId = (it != database.categories.end_it()) ? (*it).id : 0;
	}

	void syncWithSelection() {
		table->setCategory(categoryService.find(currentCategoryId));
		categories->setSelectedId(currentCategoryId);
	}

	bool parseDateInput(const std::string& s, Date& out) const {
		std::istringstream iss(s);
		int d = 0, m = 0, y = 0;
		char sep1 = 0, sep2 = 0;
		iss >> d >> sep1 >> m >> sep2 >> y;

		if (sep1 != sep2 || (sep1 != '/' && sep1 != '.' && sep1 != '-') || !iss.eof()) {
			return false;
		}

		std::string rest;
		if (iss >> rest) return false;

		out = Date(d, m, y < 100 ? 2000 + y : y);
		return out.isValid();
	}
public:
    TasksScene(Database& db)
		: database(db), taskService(db), categoryService(db){
			auto lp = std::make_unique<Panel>();
			leftPanel = lp.get();
			leftPanel->setTitle("categories");
			leftPanel->setAccent(Color(221, 237, 228));
			addWidget(std::move(lp));

			auto rp = std::make_unique<Panel>();
			rightPanel = rp.get();
			rightPanel->setTitle("tasks");
			rightPanel->setAccent(Color(247, 215, 222));
			addWidget(std::move(rp));

			auto cat = std::make_unique<CategoryListView>();
			categories = cat.get();
			categories->setDatabase(&database);
			addWidget(std::move(cat));

			auto r = std::make_unique<ProgressRing>();
			ring = r.get();
			addWidget(std::move(r));

			auto t = std::make_unique<TaskTable>();
			table = t.get();
			table->setService(&taskService);
			addWidget(std::move(t));

			auto ti = std::make_unique<TextField>();
			titleInput = ti.get();
			titleInput->setPlaceholder("name of the category or task");
			addWidget(std::move(ti));

			auto di = std::make_unique<TextField>();
			deadlineInput = di.get();
			deadlineInput->setPlaceholder("dd/mm/yy");
			addWidget(std::move(di));

			auto atb = std::make_unique<PillButton>("+ task", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			addTaskButton = atb.get();
			addWidget(std::move(atb));

			auto asb = std::make_unique<PillButton>("+ subtask", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			addSubtaskButton = asb.get();
			addWidget(std::move(asb));

			auto acb = std::make_unique<PillButton>("+", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			addCategoryButton = acb.get();
			addWidget(std::move(acb));

			auto rcb = std::make_unique<PillButton>("-", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			removeCategoryButton = rcb.get();
			addWidget(std::move(rcb));

			auto rnb = std::make_unique<PillButton>("=", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			renameCategoryButton = rnb.get();
			addWidget(std::move(rnb));

			auto ub = std::make_unique<PillButton>("^", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			upButton = ub.get();
			addWidget(std::move(ub));

			auto db_btn = std::make_unique<PillButton>("v", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			downButton = db_btn.get();
			addWidget(std::move(db_btn));

			auto pb = std::make_unique<PillButton>("priority", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			priorityButton = pb.get();
			addWidget(std::move(pb));

			auto dlb = std::make_unique<PillButton>("deadline", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			deadlineButton = dlb.get();
			addWidget(std::move(dlb));

			auto sdb = std::make_unique<PillButton>("set date", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			setDeadlineButton = sdb.get();
			addWidget(std::move(sdb));

			auto rtb = std::make_unique<PillButton>("rename", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			renameTaskButton = rtb.get();
			addWidget(std::move(rtb));

			auto rmb = std::make_unique<PillButton>("delete", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			removeTaskButton = rmb.get();
			addWidget(std::move(rmb));

			//event dispatcer:

			addTaskButton->subscribe([this](const events::ClickEvent&) {
				if (currentCategoryId != 0 && !titleInput->getText().empty()) {
					Date noDeadline;
					try {
						taskService.addTask(currentCategoryId, titleInput->getText(), medium, noDeadline);
						titleInput->clear();
						syncWithSelection();
					} catch (const errors& e) { std::cout << "add task: " << e.msg() << "\n"; }
				}
			});

			addSubtaskButton->subscribe([this](const events::ClickEvent&) {
				Task* parent = table->selectedTask();
				if (parent != nullptr && !titleInput->getText().empty()) {
					try {
						taskService.addSubtask(parent->id(), titleInput->getText());
						titleInput->clear();
						syncWithSelection();
					} catch (const errors& e) { std::cout << "add subtask: " << e.msg() << "\n"; }
				}
			});

			addCategoryButton->subscribe([this](const events::ClickEvent&) {
				if (!titleInput->getText().empty()) {
					Category& created = categoryService.addCategory(titleInput->getText());
					currentCategoryId = created.id;
					titleInput->clear();
					syncWithSelection();
				}
			});

			removeCategoryButton->subscribe([this](const events::ClickEvent&) {
				if (currentCategoryId != 0) {
					categoryService.removeCategory(currentCategoryId);
					pickFirstCategory();
					syncWithSelection();
				}
			});

			renameCategoryButton->subscribe([this](const events::ClickEvent&) {
				if (currentCategoryId != 0 && !titleInput->getText().empty()) {
					categoryService.renameCategory(currentCategoryId, titleInput->getText());
					titleInput->clear();
				}
			});

			upButton->subscribe([this](const events::ClickEvent&) {
				if (currentCategoryId != 0) {
					categoryService.moveUp(currentCategoryId);
					syncWithSelection();
				}
			});

			downButton->subscribe([this](const events::ClickEvent&) {
				if (currentCategoryId != 0) {
					categoryService.moveDown(currentCategoryId);
					syncWithSelection();
				}
			});

			priorityButton->subscribe([this](const events::ClickEvent&) {
				if (Task* selected = table->selectedTask()) {
					Priority next = high;
					if (selected->getPriority() == high) next = medium;
					else if (selected->getPriority() == medium) next = low;
					taskService.setPriority(selected->id(), next);
					table->select(selected->id());
				}
			});

			deadlineButton->subscribe([this](const events::ClickEvent&) {
				if (Task* selected = table->selectedTask()) {
					Date today = todayDate();
					Date current = selected->getDeadline();
					Date next;
					if (current == today) next = addDays(today, 1);
					else if (current == addDays(today, 1)) next = addDays(today, 3);
					else if (current == addDays(today, 3)) next = addDays(today, 7);
					else if (current == addDays(today, 7)) next = Date();
					else next = today;
					taskService.setDeadline(selected->id(), next);
					table->rebuild();
					table->select(selected->id());
				}
			});

			setDeadlineButton->subscribe([this](const events::ClickEvent&) {
				if (Task* selected = table->selectedTask()) {
					Date d;
					if (parseDateInput(deadlineInput->getText(), d)) {
						taskService.setDeadline(selected->id(), d);
						deadlineInput->clear();
						table->rebuild();
						table->select(selected->id());
					} else {
						std::cout << "enter the date as dd/mm/yy" << std::endl;
					}
				} else {
					std::cout << "at first, choose a task" << std::endl;
				}
			});

			renameTaskButton->subscribe([this](const events::ClickEvent&) {
				if (Task* selected = table->selectedTask()) {
					if (!titleInput->getText().empty()) {
						taskService.renameTask(selected->id(), titleInput->getText());
						titleInput->clear();
						syncWithSelection();
						table->select(selected->id());
					}
				}
			});

			removeTaskButton->subscribe([this](const events::ClickEvent&) {
				if (Task* selected = table->selectedTask()) {
					taskService.removeTask(selected->id());
					syncWithSelection();
				}
			});
		}

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		leftPanel->setPosition(Vec2(L.dx(40.f), L.dy(40.f)));
		leftPanel->setSize(Vec2(L.dx(250.f), L.dy(600.f)));

		rightPanel->setPosition(Vec2(L.dx(300.f), L.dy(40.f)));
		rightPanel->setSize(Vec2(L.dx(640.f), L.dy(600.f)));

		categories->setPosition(Vec2(L.dx(52.f), L.dy(96.f)));
		categories->setSize(Vec2(L.dx(226.f), L.dy(320.f)));

		ring->setPosition(Vec2(L.dx(115.f), L.dy(452.f)));
		ring->setSize(Vec2(L.dx(130.f), L.dy(130.f)));

		table->setPosition(Vec2(L.dx(316.f), L.dy(96.f)));
		table->setSize(Vec2(L.dx(608.f), L.dy(420.f)));

		titleInput->setPosition(Vec2(L.dx(316.f), L.dy(520.f)));
		titleInput->setSize(Vec2(L.dx(460.f), L.dy(30.f)));

		deadlineInput->setPosition(Vec2(L.dx(746.f), L.dy(520.f)));
		deadlineInput->setSize(Vec2(L.dx(170.f), L.dy(30.f)));
		deadlineInput->setPlaceholder("dd.mm.yyyy");

		addTaskButton->setPosition(Vec2(L.dx(316.f), L.dy(556.f)));
		addTaskButton->setSize(Vec2(L.dx(150.f), L.dy(30.f)));

		addSubtaskButton->setPosition(Vec2(L.dx(476.f), L.dy(556.f)));
		addSubtaskButton->setSize(Vec2(L.dx(150.f), L.dy(30.f)));

		const float btnY = 592.f;
		const float btnH = 28.f;
		addCategoryButton->setPosition(Vec2(L.dx(52.f),  L.dy(btnY)));
		addCategoryButton->setSize(Vec2(L.dx(42.f), L.dy(btnH)));
		removeCategoryButton->setPosition(Vec2(L.dx(98.f),  L.dy(btnY)));
		removeCategoryButton->setSize(Vec2(L.dx(42.f), L.dy(btnH)));
		renameCategoryButton->setPosition(Vec2(L.dx(144.f), L.dy(btnY)));
		renameCategoryButton->setSize(Vec2(L.dx(42.f), L.dy(btnH)));
		upButton->setPosition(Vec2(L.dx(190.f), L.dy(btnY)));
		upButton->setSize(Vec2(L.dx(42.f), L.dy(btnH)));
		downButton->setPosition(Vec2(L.dx(236.f), L.dy(btnY)));
		downButton->setSize(Vec2(L.dx(42.f), L.dy(btnH)));

		const float actionY = 594.f;
		const float actionW = 110.f;
		const float actionH = 28.f;
		const float actionGap = 8.f;
		priorityButton->setPosition(Vec2(L.dx(316.f), L.dy(actionY)));
		priorityButton->setSize(Vec2(L.dx(actionW), L.dy(actionH)));
		deadlineButton->setPosition(Vec2(L.dx(316.f + actionW + actionGap), L.dy(actionY)));
		deadlineButton->setSize(Vec2(L.dx(actionW), L.dy(actionH)));
		setDeadlineButton->setPosition(Vec2(L.dx(316.f + 2 * (actionW + actionGap)), L.dy(actionY)));
		setDeadlineButton->setSize(Vec2(L.dx(actionW), L.dy(actionH)));
		renameTaskButton->setPosition(Vec2(L.dx(316.f + 3 * (actionW + actionGap)), L.dy(actionY)));
		renameTaskButton->setSize(Vec2(L.dx(actionW), L.dy(actionH)));
		removeTaskButton->setPosition(Vec2(L.dx(316.f + 4 * (actionW + actionGap)), L.dy(actionY)));
		removeTaskButton->setSize(Vec2(L.dx(actionW), L.dy(actionH)));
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
		table->setCategory(categoryService.find(currentCategoryId));
    }

	void onExit() override { std::cout << "Left TasksScene\n"; }

	void handleEvent(const Event& e) override {
		for (int i = 0; i < widgets.getsize(); ++i) widgets[i]->handleEvent(e);
	}

	void update(float dt) override {
        (void)dt;

		if (categories->getSelectedId() != currentCategoryId && categories->getSelectedId() != 0) {
			currentCategoryId = categories->getSelectedId();
			syncWithSelection();
		}

		const bool enterPressed = titleInput->takeSubmit();
		if (enterPressed && currentCategoryId != 0 && !titleInput->getText().empty()) {
			Date noDeadline;
			try {
				taskService.addTask(currentCategoryId, titleInput->getText(), medium, noDeadline);
				titleInput->clear();
				syncWithSelection();
			}
			catch (const errors& e) { std::cout << "add task: " << e.msg() << "\n"; }
		}

		Category* current = categoryService.find(currentCategoryId);

		Task* selected = table->selectedTask();

		if (deadlineInput->takeSubmit()) {
			Task* selected = table->selectedTask();

			if (selected == nullptr) {
				std::cout << "at first, choose a task\n";
			}
			else {
				Date d;
				if (parseDateInput(deadlineInput->getText(), d)) {
					taskService.setDeadline(selected->id(), d);
					deadlineInput->clear();
					table->rebuild();
					table->select(selected->id());
				}
				else {
					std::cout << "enter the date as dd/mm/yy\n";
				}
			}
		}

		ring->setRatio(current != nullptr ? current->progres() : 0.0);
    }

	void draw(sf::RenderTarget& target) override {
		target.clear(sf::Color(28, 32, 40));
		for (int i = 0; i < widgets.getsize(); ++i) 
            widgets[i]->draw(target);

		Layout L;
		L.setSize(screen.x, screen.y);

		sf::RectangleShape line(sf::Vector2f(L.dx(226.f), 1.f));
		line.setPosition(sf::Vector2f(L.dx(52.f), L.dy(436.f)));
		line.setFillColor(sf::Color(231, 225, 218));
		target.draw(line);
	}

	std::string name() const override { return "TasksScene"; }
};

class SessionScene : public Scene {
private:
	Database& database;
	TaskService taskService;
	CategoryService categoryService;
	SessionService sessionService;

	Panel* leftPanel = nullptr;
	Panel* middlePanel = nullptr;
	Panel* rightPanel = nullptr;
	CategoryListView* categories = nullptr;
	TaskTable* table = nullptr;
	ProgressRing* ring = nullptr;
	PillButton* startButton = nullptr;
	PillButton* pauseButton = nullptr;
	PillButton* resetButton = nullptr;

	std::string clockText = "00:00";
	std::string taskText = "no chosen task";
	std::string counterText = "Pomodoro: 0";

	int currentCategoryId = 0;

	void pickFirstCategory() {
		Listiterator<Category> it = database.categories.begin();
		currentCategoryId = (it != database.categories.end_it()) ? (*it).id : 0;
	}

	void syncWithSelection() {
		table->setCategory(categoryService.find(currentCategoryId));
		categories->setSelectedId(currentCategoryId);
	}
public:
	SessionScene(Database& db)
		: database(db), taskService(db), categoryService(db), sessionService(db){
			auto lp = std::make_unique<Panel>();
			leftPanel = lp.get();
			leftPanel->setTitle("Categories");
			leftPanel->setAccent(Color(221, 237, 228));
			addWidget(std::move(lp));

			auto mp = std::make_unique<Panel>();
			middlePanel = mp.get();
			middlePanel->setTitle("Tasks");
			middlePanel->setAccent(Color(239, 228, 206));
			addWidget(std::move(mp));

			auto rp = std::make_unique<Panel>();
			rightPanel = rp.get();
			rightPanel->setTitle("Session");
			rightPanel->setAccent(Color(247, 215, 222));
			addWidget(std::move(rp));

			auto cat = std::make_unique<CategoryListView>();
			categories = cat.get();
			categories->setDatabase(&database);
			addWidget(std::move(cat));

			auto t = std::make_unique<TaskTable>();
			table = t.get();
			table->setService(&taskService);
			addWidget(std::move(t));

			auto r = std::make_unique<ProgressRing>();
			ring = r.get();
			addWidget(std::move(r));

			auto sb = std::make_unique<PillButton>("start", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			startButton = sb.get();
			addWidget(std::move(sb));

			auto pb = std::make_unique<PillButton>("pause", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			pauseButton = pb.get();
			addWidget(std::move(pb));

			auto rb = std::make_unique<PillButton>("reset", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
			resetButton = rb.get();
			addWidget(std::move(rb));

			startButton->subscribe([this](const events::ClickEvent&) { sessionService.start(); });
       		pauseButton->subscribe([this](const events::ClickEvent&) { sessionService.pause(); });
        	resetButton->subscribe([this](const events::ClickEvent&) { sessionService.reset(); });
		}

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		leftPanel->setPosition(Vec2(L.dx(40.f), L.dy(40.f)));
		leftPanel->setSize(Vec2(L.dx(200.f), L.dy(600.f)));

		middlePanel->setPosition(Vec2(L.dx(252.f), L.dy(40.f)));
		middlePanel->setSize(Vec2(L.dx(400.f), L.dy(600.f)));

		rightPanel->setPosition(Vec2(L.dx(664.f), L.dy(40.f)));
		rightPanel->setSize(Vec2(L.dx(296.f), L.dy(600.f)));

		categories->setPosition(Vec2(L.dx(52.f), L.dy(96.f)));
		categories->setSize(Vec2(L.dx(176.f), L.dy(520.f)));

		table->setPosition(Vec2(L.dx(268.f), L.dy(96.f)));
		table->setSize(Vec2(L.dx(368.f), L.dy(500.f)));

		ring->setPosition(Vec2(L.dx(724.f), L.dy(96.f)));
		ring->setSize(Vec2(L.dx(220.f), L.dy(220.f)));

		startButton->setPosition(Vec2(L.dx(676.f), L.dy(377.f)));
		startButton->setSize(Vec2(L.dx(130.f), L.dy(34.f)));

		pauseButton->setPosition(Vec2(L.dx(816.f), L.dy(377.f)));
		pauseButton->setSize(Vec2(L.dx(130.f), L.dy(34.f)));

		resetButton->setPosition(Vec2(L.dx(676.f), L.dy(421.f)));
		resetButton->setSize(Vec2(L.dx(270.f), L.dy(34.f)));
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
		if (categories->getSelectedId() != currentCategoryId && categories->getSelectedId() != 0) {
			currentCategoryId = categories->getSelectedId();
			syncWithSelection();
		}

		if (Task* selected = table->selectedTask()) {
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
		ring->setRatio(timer.progress());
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
		drawText(target, display, clockText, Vec2(L.dx(810.f) - clockWidth * 0.5f, L.dy(322.f)), clockSize, sf::Color(74, 59, 51));

		const int smallSize = (int)L.fontsize(14.f);
		const float taskWidth = textWidth(body, taskText, smallSize);
		drawText(target, body, taskText, Vec2(L.dx(810.f) - taskWidth * 0.5f, L.dy(476.f)), smallSize, sf::Color(138, 126, 116));

		const float counterWidth = textWidth(body, counterText, smallSize);
		drawText(target, body, counterText, Vec2(L.dx(810.f) - counterWidth * 0.5f, L.dy(502.f)), smallSize, sf::Color(138, 126, 116));

		const char* stateText = "press start";
		if (sessionService.getTimer().getState() == TimerState::Work) stateText = "work";
		if (sessionService.getTimer().getState() == TimerState::Break) stateText = "break";
		if (sessionService.getTimer().getState() == TimerState::Paused) stateText = "pause";

		const int stateSize = (int)L.fontsize(16.f);
		const float stateWidth = textWidth(display, stateText, stateSize);
		drawText(target, display, stateText, Vec2(L.dx(810.f) - stateWidth * 0.5f, L.dy(536.f)), stateSize, sf::Color(74, 59, 51));
	}

	std::string name() const override { return "SessionScene"; }
};

class StatsScene : public Scene{
private:
	Database& database;
	Stats stats;
	
	Panel* summaryPanel = nullptr;
	Panel* chartPanel = nullptr;
	BarChart* chart = nullptr;
	PillButton* weekButton = nullptr;
	PillButton* monthButton = nullptr;

	Period period = Period::Week;

	void updateChart(){
		Array<StatPoint> points = stats.series(period);

		Array<double> values;
		Array<std::string> labels;

		for (int i = 0; i<points.getsize(); i++){
			values.push_back((double)(points[i].minutes));
			labels.push_back(points[i].label);
		}

		chart->setData(values, labels);
		chart->setShowLabels(true);
		chart->setLabelStep(period == Period::Week ? 1 : 2);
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
	StatsScene(Database& db): database(db), stats(db.sessions){
		auto sp = std::make_unique<Panel>();
		summaryPanel = sp.get();
		summaryPanel->setTitle("Summary");
		summaryPanel->setAccent(Color(221, 237, 228));
		addWidget(std::move(sp));

		auto cp = std::make_unique<Panel>();
		chartPanel = cp.get();
		chartPanel->setTitle("Activity");
		chartPanel->setAccent(Color(239, 228, 206));
		addWidget(std::move(cp));

		auto c = std::make_unique<BarChart>();
		chart = c.get();
		addWidget(std::move(c));

		auto wb = std::make_unique<PillButton>("week", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
		weekButton = wb.get();
		addWidget(std::move(wb));

		auto mb = std::make_unique<PillButton>("month", Vec2(0.f, 0.f), Vec2(0.f, 0.f));
		monthButton = mb.get();
		addWidget(std::move(mb));

		weekButton->subscribe([this](const events::ClickEvent&) {
            period = Period::Week;
            updateChart();
        });

        monthButton->subscribe([this](const events::ClickEvent&) {
            period = Period::Month;
            updateChart();
        });
	}

	void onResize(Vec2 size) override {
		Layout L;
		L.setSize(size.x, size.y);

		summaryPanel->setPosition(Vec2(L.dx(40.f), L.dy(40.f)));
		summaryPanel->setSize(Vec2(L.dx(890.f), L.dy(150.f)));

		chartPanel->setPosition(Vec2(L.dx(40.f), L.dy(206.f)));
		chartPanel->setSize(Vec2(L.dx(890.f), L.dy(434.f)));

		weekButton->setPosition(Vec2(L.dx(640.f), L.dy(254.f)));
		weekButton->setSize(Vec2(L.dx(120.f), L.dy(30.f)));

		monthButton->setPosition(Vec2(L.dx(770.f), L.dy(254.f)));
		monthButton->setSize(Vec2(L.dx(120.f), L.dy(30.f)));

		chart->setPosition(Vec2(L.dx(64.f), L.dy(290.f)));
		chart->setSize(Vec2(L.dx(840.f), L.dy(300.f)));
	}

	void onEnter() override { 
		std::cout << "Entered StatsScene\n"; 
		updateChart();
	}

	void onExit() override { std::cout << "Left StatsScene\n"; }

	void handleEvent(const Event& e) override {
		for (int i = 0; i < widgets.getsize(); ++i) widgets[i]->handleEvent(e);
	}

	void update(float dt) override {(void)dt;}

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
