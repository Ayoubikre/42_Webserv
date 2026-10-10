#include <iostream>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include <fcntl.h>

#define PORT 8080
#define ft_log_(x) std::cout << x
#define ft_log(x) std::cout << x << std::endl
#define ft_log_r(x) std::cerr << x << std::endl


int main()
{
    int s_fd=socket(AF_INET,SOCK_STREAM,0);
    if(s_fd<0)
    {
        ft_log_r("socket creatin failed");
        return -1;
    }

    int opt=1;
    if (setsockopt(s_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        ft_log_r("setsockopt failed");
        return -1;
    }

    fcntl(s_fd, F_SETFL, O_NONBLOCK, FD_CLOEXEC);


    struct sockaddr_in server_addr;
    std::memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(s_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        ft_log_r("bind failed");
        return 1;
    }
    
    listen(s_fd, 10);

    std::vector<struct pollfd> fds;
    struct pollfd pfd;
    pfd.fd = s_fd;
    pfd.events = POLLIN; // Monitor for incoming data/connections
    fds.push_back(pfd);

    std::cout << "Listening on http://localhost:" << PORT << "...\n";
    while(1);
}



