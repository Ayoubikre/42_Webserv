#include <iostream>
#include <string>

#define ft_log_(x) std::cout<< x
#define ft_log(x) std::cout<< x <<std::endl


// 1. The complete struct (headers ignored for now)
struct RequestInfo {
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
