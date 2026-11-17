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
#include <sys/types.h>
#include <dirent.h>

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

        ServerConfig s_conf;
        LocationConfig s_location;

        std::string full_path;

        bool cgi_exc;
        std::string cgi_path;


    private:
            //  Get :
        void ft_handle_Get(Client& client);
        void ft_handle_G_dir(Client& client, int& fd);
        void ft_handle_G_autoindex(Client& client);
        void ft_handle_G_files(Client& client, struct stat& info, int& fd);
        std::string ft_mime_types();

            //  Post :
        void ft_handle_Post(Client& client);

            //  Delet :
        void ft_handle_Delete(Client& client);

            //  Red :
        void ft_handle_Redirect(Client& client);
        void ft_handle_Redirect_2(Client& client);

            //  Cgi :
        bool ft_is_cgi();
        void ft_handle_cgi();

            //  Errors :
        int ft_error_1(Client& client);
        void ft_error_2(Client& client);
        void ft_handle_error(Client& client, int s);
        void ft_handle_error_2(Client& client, int s);

            //  Others :
        std::vector<std::string> ft_split(const std::string& str, char del) const;
        std::string ft_to_lower(const std::string& str) const;


            // init :
        int ft_select_server(Config& conf);
        int ft_validate_path();
        int ft_select_location();
        int ft_validate_methods();
        void ft_init_cgi_var();
        void ft_resolve_full_path();
        int ft_handle_path(std::string t, int f, struct stat &info,int &fd);


    public:
        Execution(Client& client);
        void ft_handle_resource(Client& client, Config& conf);
};

template <typename T>
std::string ft_to_string(T value)
{
    std::ostringstream ss;
    ss << value;
    return ss.str();
}

// later : remove .back()
// later : ft_resolve_full_path()
// later : encodeing space -> %20 ,ft_handle_G_autoindex()
// later : url encoding , ft_handle_Redirect_2()
// later : 



ft_handle_Post(client)
│
├── Is CGI requested?
│   ├── Yes
│   │   ├── ft_handle_path(full_path, 0, info, fd)
│   │   ├── Failure → Error response + return
│   │   ├── Not a regular file → Close FD → 403
│   │   ├── Close validation FD
│   │   ├── Execute CGI (later)
│   │   └── Return
│   │
│   └── No → Continue
│
├── Is upload enabled?
│   └── No → 403 + return
│

├── Check Content-Type
│   └── multipart/form-data → 415 + return
│
// ├── Validate destination filename
// │   └── Request path ends with "/" → 400 + return
// │
// ├── Build upload destination using _uploadStore
// │
// ├── Shared filesystem validation
// │   ├── ft_handle_path(destination, 1, info, fd)
// │   ├── Failure → Error response + return
// │   └── Success → Parent directories are valid
│
├── Create file
│   ├── O_WRONLY | O_CREAT | O_EXCL
│   │
│   ├── Failure
│   │   ├── EEXIST → 409
│   │   ├── ENOENT / ENOTDIR → 404
│   │   ├── EACCES / EPERM / EROFS / ELOOP → 403
│   │   ├── Other → 500
│   │   └── Error response + return
│   │
│   └── Success
│
// ├── Write request body
// │   ├── Handle partial writes
// │   ├── EINTR → Retry
// │   ├── Write failure
// │   │   ├── Close FD
// │   │   ├── Remove incomplete file
// │   │   └── Error response + return
// │   └── All bytes written → Continue
// │
// ├── Close FD
// │   ├── Failure → Attempt to remove file → 500
// │   └── Success
// │
├── Prepare response
│   ├── status_code = 201
│   ├── Close previous response FD if necessary
│   ├── body_fd = -1
│   ├── Clear headers
│   ├── Clear body
│   ├── body_size = 0
│   ├── Location (if uploaded file has a public URL)
│   └── Content-Length = 0
│
└── Return