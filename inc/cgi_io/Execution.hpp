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
#include "../http/client.hpp"
#include "../http/HttpResponse.hpp"


#define ft_log_(x) std::cout << x
#define ft_log(x) std::cout << x << std::endl
#define ft_log_r(x) std::cerr << x << std::endl


class Execution
{
    private:
        int status;
        
        HttpRequest req;
        HttpResponse rsp;

        ServerConfig s_conf;
        LocationConfig s_info;

        std::string full_path;
        bool cgi_exc;
        std::string cgi_intr;

        void ft_handle_Get();
        void ft_handle_G_files(struct stat& info);
        void ft_handle_G_dir(struct stat& info);
        void ft_handle_G_autoindex(struct stat& info);

        void ft_handle_Post();


        void ft_handle_Delete();


        void ft_handle_Redirect();

        bool ft_is_cgi();
        void ft_handle_cgi();


        void ft_set_rsp_err(Client& client);

    public:
        Execution(Client& client, Config& conf);
        void ft_handle_resource(Client& client);
        
};

void ft_set_error(Client& client, int status);
