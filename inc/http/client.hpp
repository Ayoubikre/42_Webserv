#pragma once

#include "./HttpRequest.hpp"
#include "./HttpResponse.hpp"
#include <string>

struct Client {

    int         fd;

    std::string request_buffer;//manuel req ,remove later
    
    
    HttpRequest parsed_req;
    HttpResponse rsp;
    

    std::string response_buffer;//manuel rsp ,remove later    
};
