#pragma once
#include <ctime>
#include <string>
#include "session.hpp"
#include "common/types.hpp"

enum class Period { Week, Month, Year };

struct StatPoint {
	std::string label;
	int minutes = 0;
};

class Stats {
private:
	SessionLog& log;
public:
    struct DayResult {
		Date day;
		int minutes = 0;
	};

    Stats(SessionLog& sessionLog) : log(sessionLog) {}

    int totalMinutes() const {return log.totalMinutes();}

    int longestSession() const {
        int best = 0;
        for (int i = 0; i < log.getsize(); ++i) {
			Session& s = log.getSession(i);
			if (s.isWork() && s.minutes > best) best = s.minutes;
		}
        return best;
    }

    DayResult bestDay() const {
        DayResult best;
		for (int i = 0; i < log.getsize(); ++i) {
			Session& s = log.getSession(i);
			if (s.isWork()){
                int minutes = log.minutesOn(s.date);
			    if (minutes > best.minutes) { 
                    best.minutes = minutes; 
                    best.day = s.date; 
                }
            }
		}
		return best;
    }

    int activeDays() const {
        int count = 0;
        for (int i = 0; i < log.getsize(); ++i) {
			Session& s = log.getSession(i);
			if (s.isWork()){
                bool seenBefore = false;
			    for (int j = 0; j < i && !seenBefore; ++j){
				    if (log.getSession(j).isWork() && log.getSession(j).date == s.date) seenBefore = true;
                }
                if (!seenBefore) count++;
            }
		}
		return count;
    }

    double averagePerDay() const {
		int days = activeDays();
		if (days == 0) return 0.0;
		return (double)(totalMinutes()) / days;
	}

    int streakDays() const {
		Date cursor = todayDate();
		if (!log.hasWorkOn(cursor)) cursor = addDays(cursor, -1);

		int streak = 0;
		while (log.hasWorkOn(cursor)) {
            streak++; 
            cursor = addDays(cursor, -1); 
        }
		return streak;
	}

    int bestStreak() {
        int best = 0;
        for (int i = 0; i < log.getsize(); ++i) {
            if (log.getSession(i).isWork()) {
                Date day = log.getSession(i).date;
                if (!log.hasWorkOn(addDays(day, -1))) {
                    int length = 0;
                    Date cursor = day;
                    while (log.hasWorkOn(cursor)) {
                        ++length;
                        cursor = addDays(cursor, 1);
                    }
                    if (length > best) {
                        best = length;
                    }
                }
            }
        }
        return best;
    }

	Array<StatPoint> series(Period period) const {
		Array<StatPoint> result;

		if (period == Period::Year) {
			int year = todayDate().year;
			for (int month = 1; month <= 12; ++month) {
				StatPoint point;
				point.label = twoDigits(month);

				int sum = 0;
				for (int i = 0; i < log.getsize(); ++i) {
					Session& s = log.getSession(i);
					if (s.isWork() && s.date.year == year && s.date.month == month) sum += s.minutes;
				}
				point.minutes = sum;
				result.push_back(point);
			}
			return result;
		}

		int days = (period == Period::Week) ? 7 : 30;
		Date today = todayDate();

		for (int i = days - 1; i >= 0; --i) {
			const Date day = addDays(today, -i);
			StatPoint point;
			point.label = (period == Period::Week) ? dateText(day) : std::to_string(day.day);
			point.minutes = log.minutesOn(day);
			result.push_back(point);
		}
		return result;
	}
};
