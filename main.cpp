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
    int s_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (s_fd < 0) {
        std::cerr << "Socket creation failed\n";
        return 1;
    }

    // ADD THIS: Allow the OS to reuse the port immediately after the server stops
        int opt = 1;
        if (setsockopt(s_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
            std::cerr << "setsockopt failed\n";
            return 1;
        } 
        

   // 2. Set socket to non-blocking (Mandatory macOS flags for webserv)
    fcntl(s_fd, F_SETFL, O_NONBLOCK, FD_CLOEXEC);


    // 3. Bind the socket to the port
    struct sockaddr_in server_addr;
    std::memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(s_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Bind failed\n";
        return 1;
    }

    // 4. Start listening for incoming connections
    listen(s_fd, 10);

    // 5. Initialize the pollfd vector (C++98 compatible)
    std::vector<struct pollfd> vec_fd;

    struct pollfd pfd;
    pfd.fd = s_fd;
    pfd.events = POLLIN;
     // Monitor for incoming data/connections
    vec_fd.push_back(pfd);

    std::cout << "Listening on http://localhost:" << PORT << "...\n";

    // 6. The Non-Blocking Event Loop
    while (true) {
        // poll() blocks until at least one FD is ready
        if (poll(&vec_fd[0], vec_fd.size(), -1) < 0) {
            std::cerr << "Poll failed\n";
            break;
        }

        // Iterate through all monitored vec_fd using a C++98 standard loop
        for (size_t i = 0; i < vec_fd.size(); ++i) {
            if (vec_fd[i].revents & POLLIN) { // If the FD is ready to read
                
                if (vec_fd[i].fd == s_fd) {
                    // A: New client connection
                    int client_fd = accept(s_fd, NULL, NULL);
                    if (client_fd >= 0) {
                        fcntl(client_fd, F_SETFL, O_NONBLOCK, FD_CLOEXEC);
                        struct pollfd client_pfd;
                        client_pfd.fd = client_fd;
                        client_pfd.events = POLLIN;
                        vec_fd.push_back(client_pfd);
                        std::cout << "New client connected! FD: " << client_fd << "\n";
                    }
                } else {
                    // B: Existing client sent data (The Request)
                    char buffer[2048];
                    int bytes_read = recv(vec_fd[i].fd, buffer, sizeof(buffer) - 1, 0);
                    
                    if (bytes_read <= 0) {
                        // Client disconnected or error
                        close(vec_fd[i].fd);
                        vec_fd.erase(vec_fd.begin() + i);
                        --i; // Adjust index after erasure
                        std::cout << "Client disconnected.\n";
                    } else {
                        // Successfully read request
                        buffer[bytes_read] = '\0';
                        std::cout << "--- Received Request ---\n" << buffer << "\n"<<"--- End of Request ---\n" ;

                        // C: Send the Response
                        // In the full project, this is where Dev 2 parses the request and Dev 3 executes your CGI script
                        std::string response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 47\r\n\r\n<h1>Hello from your basic Webserv server!</h1>";
                        
                        send(vec_fd[i].fd, response.c_str(), response.length(), 0);

                        // Disconnect client after serving (simplifies testing)
                        close(vec_fd[i].fd);
                        vec_fd.erase(vec_fd.begin() + i);
                        --i;
                    }
                }
            }
        }
    }
    close(s_fd);
    return 0;
}