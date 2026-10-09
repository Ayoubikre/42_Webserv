// #include "main.hpp"

// void ft_fill(RequestInfo& fake_req)
// {
    
//     fake_req.method = "GET";
//     fake_req.uri = "/index.html";
//     fake_req.query_string = "";
    
//     fake_req.physical_path = "www/index.html"; // The actual file you will open

//     fake_req.is_directory = false;
//     fake_req.autoindex = false;
//     fake_req.cgi_executable = "";
//     fake_req.upload_store = "";
//     fake_req.body_fd = -1;

//     return;
// }

// void ft_print(RequestInfo& fake_req)
// {
//     ft_log( "Method: " << fake_req.method);
//     ft_log( "uri: " << fake_req.uri);
//     ft_log( "query_string: " << fake_req.query_string);
    
//     ft_log( "physical_path: " << fake_req.physical_path);

//     ft_log( "is_directory: " << fake_req.is_directory);
//     ft_log( "autoindex: " << fake_req.autoindex);
//     ft_log( "cgi_executable: " << fake_req.cgi_executable);
//     ft_log( "upload_store: " << fake_req.upload_store);
//     ft_log( "body_fd: " << fake_req.body_fd);
// }

// int main() {
//     RequestInfo req;

//     ft_fill(req);
//     ft_print(req);

//     return 0;
// }

