#pragma once


#include <sys/stat.h>
#include <iostream>
#include <vector>
#include <map>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include <fcntl.h>
#include <sstream>
#include <fstream>
#include <cerrno>
#include <cctype>
#include <cstdio>
#include <stdexcept>

#include "../http/HttpRequest.hpp"
#include "../http/config.hpp"

#define ft_log_(x) std::cout << x
#define ft_log(x) std::cout << x << std::endl
#define ft_log_r(x) std::cerr << x << std::endl


class Execution
{
    private:
        int status;
        
        HttpRequest req;

        ServerConfig s_conf;
        LocationConfig s_info;

        std::string full_path;
        bool cgi_exc;
        std::string cgi_intr;


    public:
        Execution(HttpRequest parsed_req, Config& conf);
        void ft_handle_resource(Client& client);
        
        void ft_handle_Get();
        void ft_handle_Post();
        void ft_handle_Delete();
};
