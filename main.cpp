#include "main.hpp"

void ft_build_response(Client& client) {
    std::ostringstream response;
    
    // 1. Status Line
    if (client.status_code == 200) {
        response << "HTTP/1.1 200 OK\r\n";
    } else if (client.status_code == 404) {
        response << "HTTP/1.1 404 Not Found\r\n";
    } else {
        response << "HTTP/1.1 500 Internal Server Error\r\n";
    }
    
    // 2. Headers & Body
    response << "Content-Type: text/html\r\n"
             << "Content-Length: " << client.raw_body.length() << "\r\n"
             << "\r\n" 
             << client.raw_body;

    // 3. Save to final outgoing buffer
    client.response_buffer = response.str();
}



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

    struct pollfd pfd;
    pfd.fd = s_fd;
    pfd.events = POLLIN;
    
    std::vector<struct pollfd> vec_fd;
    vec_fd.push_back(pfd);

    ft_log("Listening on http://localhost:" << PORT );
    

    std::map<int, Client> clients;
    
    while(1)
    {
        if (poll(&vec_fd[0], vec_fd.size(), -1) < 0) {
            ft_log_r("Poll failed");
            break;
        }    
        
        for (size_t i = 0; i < vec_fd.size(); ++i) {

            if (vec_fd[i].revents & POLLIN)
            { 
                if (vec_fd[i].fd == s_fd)
                {
                    int client_fd = accept(s_fd, NULL, NULL);

                    if (client_fd >= 0) {
                        fcntl(client_fd, F_SETFL, O_NONBLOCK, FD_CLOEXEC);

                        struct pollfd client_pfd;
                            client_pfd.fd = client_fd;
                            client_pfd.events = POLLIN;

                        vec_fd.push_back(client_pfd);

                        clients[client_fd] = Client();
                        clients[client_fd].fd = client_fd;

                        ft_log("New client connected! FD: " << client_fd);
                    }
                } 
                else
                {
                    char buffer[2048];
                    int bytes_read = recv(vec_fd[i].fd, buffer, sizeof(buffer) - 1, 0);
                    
                    if (bytes_read <= 0) {
                        close(vec_fd[i].fd);
                        clients.erase(vec_fd[i].fd);
                        vec_fd.erase(vec_fd.begin() + i);
                        --i;
                        ft_log("Client disconnected.");
                    }
                    else 
                    {
                        buffer[bytes_read] = '\0';
                        ft_log("--- Received Request ---\n" << buffer << "\n"<<"--- End of Request ---\n");

                        HttpRequest fake_req;

                        fake_req.method = "GET";

                        fake_req.uri = "/index.php";
                        fake_req.query_string = "user=ayoub&action=test";
                        fake_req.physical_path = "www/index.html";
                        fake_req.is_directory = false;
                        fake_req.autoindex = false;
                        fake_req.cgi_executable = "";
                        fake_req.upload_store = "";
                        fake_req.body_fd = -1;   
                        
                        // fake_req.method = "GET";
                        // fake_req.uri = "/test.php";
                        // fake_req.query_string = "user=ayoub&action=test";
                        // fake_req.physical_path = "www/cgi-bin/test.php";
                        // fake_req.is_directory = false;
                        // fake_req.autoindex = false;
                        // fake_req.cgi_executable = "/usr/bin/php-cgi";
                        // fake_req.upload_store = "";
                        // fake_req.body_fd = -1;


                        clients[vec_fd[i].fd].parsed_req = fake_req;

                        ft_start_cgi(clients[vec_fd[i].fd]);

                        ft_build_response(clients[vec_fd[i].fd]);

                        vec_fd[i].events = POLLOUT;
                    }
                }
            }
            else if (vec_fd[i].revents & POLLOUT)
            {
                int fd = vec_fd[i].fd;
                std::string &res = clients[fd].response_buffer;

                send(fd, res.c_str(), res.length(), 0);

                // Clean up and disconnect after sending (for testing)
                close(fd);
                clients.erase(fd);
                vec_fd.erase(vec_fd.begin() + i);
                --i;
                
                ft_log("Response sent and client disconnected.");
            }
        }
    }
    close(s_fd);
    return 0;
}