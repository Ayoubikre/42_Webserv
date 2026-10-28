#ifndef EXC.HPP
#define EXC.HPP

#include "../main.hpp"

class exc
{
    private:
        HttpRequest req;
        ServerConfig server;
        LocationConfig info;

        std::string f_path;
        bool is_cgi;
        std::string cgi_intr;

    public:
        exc(HttpRequest& req,ServerConfig& server);
        
        
};


#endif