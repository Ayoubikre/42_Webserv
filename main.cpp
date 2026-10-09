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

int main() {
    // 1. Create the listening socket
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        std::cerr << "Socket creation failed\n";
        return 1;
    }

    // 2. Set socket to non-blocking (Mandatory macOS flags for webserv)
    fcntl(listen_fd, F_SETFL, O_NONBLOCK, FD_CLOEXEC);

    // 3. Bind the socket to the port
    struct sockaddr_in server_addr;
    std::memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(listen_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Bind failed\n";
        return 1;
    }

    // 4. Start listening for incoming connections
    listen(listen_fd, 10);

    // 5. Initialize the pollfd vector (C++98 compatible)
    std::vector<struct pollfd> fds;
    struct pollfd pfd;
    pfd.fd = listen_fd;
    pfd.events = POLLIN; // Monitor for incoming data/connections
    fds.push_back(pfd);

    std::cout << "Listening on http://localhost:" << PORT << "...\n";

    // 6. The Non-Blocking Event Loop
    while (true) {
        // poll() blocks until at least one FD is ready
        if (poll(&fds[0], fds.size(), -1) < 0) {
            std::cerr << "Poll failed\n";
            break;
        }

        // Iterate through all monitored FDs using a C++98 standard loop
        for (size_t i = 0; i < fds.size(); ++i) {
            if (fds[i].revents & POLLIN) { // If the FD is ready to read
                
                if (fds[i].fd == listen_fd) {
                    // A: New client connection
                    int client_fd = accept(listen_fd, NULL, NULL);
                    if (client_fd >= 0) {
                        fcntl(client_fd, F_SETFL, O_NONBLOCK, FD_CLOEXEC);
                        struct pollfd client_pfd;
                        client_pfd.fd = client_fd;
                        client_pfd.events = POLLIN;
                        fds.push_back(client_pfd);
                        std::cout << "New client connected! FD: " << client_fd << "\n";
                    }
                } else {
                    // B: Existing client sent data (The Request)
                    char buffer[2048];
                    int bytes_read = recv(fds[i].fd, buffer, sizeof(buffer) - 1, 0);
                    
                    if (bytes_read <= 0) {
                        // Client disconnected or error
                        close(fds[i].fd);
                        fds.erase(fds.begin() + i);
                        --i; // Adjust index after erasure
                        std::cout << "Client disconnected.\n";
                    } else {
                        // Successfully read request
                        buffer[bytes_read] = '\0';
                        std::cout << "--- Received Request ---\n" << buffer << "\n";

                        // C: Send the Response
                        // In the full project, this is where Dev 2 parses the request and Dev 3 executes your CGI script
                        std::string response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 47\r\n\r\n<h1>Hello from your basic Webserv server!</h1>";
                        
                        send(fds[i].fd, response.c_str(), response.length(), 0);

                        // Disconnect client after serving (simplifies testing)
                        close(fds[i].fd);
                        fds.erase(fds.begin() + i);
                        --i;
                    }
                }
            }
        }
    }
    close(listen_fd);
    return 0;
}