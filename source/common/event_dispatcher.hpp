#pragma once
#include <functional>

#include "common/vector.hpp"

namespace events {

class Event {
public:
	virtual ~Event() {};
};

class ClickEvent : public Event {
public:
	int x = 0, y = 0;
	ClickEvent(int dot_x, int dot_y) { x = dot_x; y = dot_y; }
};

class KeyEvent : public Event {
public:
	char32_t key = 0;
	int code = 0;
	KeyEvent(char32_t k, int c = 0) { key = k; code = c; }
};

template <typename T>
class EventDispatcher {
public:
	Array<std::function<void(const T&)>> listeners;

	EventDispatcher() {
		static_assert(std::is_base_of<Event, T>::value, "T must inherit from Event");
	}

	void subscribe(std::function<void(const T&)> callback) {
		listeners.push_back(callback);
	}

	void dispatch(const T& event) {
		for (int i = 0; i < listeners.getsize(); ++i) listeners[i](event);
	}

	int listenerCount() const { return listeners.getsize(); }
};

class Keyboard : public EventDispatcher<KeyEvent> {
private:
	Keyboard() {}
public:
	static Keyboard& instance() { static Keyboard keyboard; return keyboard; }

	void pressKey(char32_t c, int code = 0) {
		KeyEvent event(c, code);
		dispatch(event);
	}
};

}