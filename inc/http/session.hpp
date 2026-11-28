#pragma once

#include "../main.hpp"

#define SS_TIMEOUT (30.0 * 60 * 1000)

struct	Session{
	std::string	id;
	size_t		visits;
    double last_activity;

};

class	sessionManager{
	private:
		std::map<std::string, Session>	ss_total;

		std::string	generateSessionId();
        double get_time();

	public:
		sessionManager();
		~sessionManager();

		Session&	createSession();
		Session*	findSession(const std::string& id);
		bool	deletSession(const std::string& id);
		void	cleanSession();
};

