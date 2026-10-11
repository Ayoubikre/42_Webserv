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

#define PORT 8080

#define ft_log_(x) std::cout << x
#define ft_log(x) std::cout << x << std::endl
#define ft_log_r(x) std::cerr << x << std::endl

struct HttpRequest {
    std::string method;         
    std::string uri;            
    std::string query_string;   

    std::string physical_path;  
    bool is_directory;          
    bool autoindex;             
    std::string cgi_executable;  
    std::string upload_store;    

    int body_fd;                
};

struct Client {
    int         fd;
    std::string request_buffer;
    std::string response_buffer; // Where your fully formatted HTTP response goes
    HttpRequest parsed_req;      // The mocked Dev 2 data

    std::string raw_body;   // Holds pure HTML/File data or CGI output
    int         status_code;
};


int main();
void ft_start_cgi(Client& client);