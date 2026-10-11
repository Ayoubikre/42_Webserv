#include "main.hpp"

void ft_start_cgi(Client& client) {
    HttpRequest& req = client.parsed_req;

    // 1. THE CGI BRANCH
    if (!req.cgi_executable.empty()) {
        ft_log("Dev 3: Routing to CGI Execution...");
        // TODO: pipe(), fork(), and execve() logic will go here
        
        client.raw_body = "<h1>CGI executed!</h1>";
        client.status_code = 200;
    }
    // 2. THE STATIC FILE BRANCH
    else {
        ft_log("Dev 3: Routing to Static File...");
        std::ifstream file(req.physical_path.c_str());
        
        if (file) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            
            client.raw_body = buffer.str();
            client.status_code = 200;
            ft_log("Dev 3: Success - Loaded " << req.physical_path);
        } else {
            client.raw_body = "<h1>404 Not Found</h1>";
            client.status_code = 404;
            ft_log("Dev 3: Error - Missing " << req.physical_path);
        }
    }
}