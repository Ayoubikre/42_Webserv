#pragma once

#include <cstddef>
#include <map>
#include <string>

struct HttpRequest
{
	std::string localHost;
	int         localPort;

	std::string method;
	std::string target;
	std::string path;
	std::string queryString;
	std::string version;
	std::map<std::string, std::string> headers;
	
	size_t contentLength;
	int    bodyFd;
	std::string    body;
};
