#pragma once

#include <cstddef>
#include <map>
#include <string>

struct HttpRequest
{
	int         localPort;
	std::string localHost;

	std::string	host;
	std::string	port;

	std::string method;
	
	std::string target;
	std::string path;
	std::string queryString;
	
	std::string version;

	std::map<std::string, std::string> headers;

	int    bodyFd;
	std::string    body;
	
	size_t b_size;
};


