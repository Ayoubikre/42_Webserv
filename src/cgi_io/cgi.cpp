#include "../../inc/main.hpp"

void ft_print2(HttpRequest& req,ServerConfig&  config)
{
    ft_log("--------- req ----------");

    ft_log("port : " << req.port );
    ft_log("method : " << req.method);
    ft_log("url : " << req.url);
    ft_log("query_string : " << req.query_string );

    ft_log("--------- config ----------");

    ft_log(config.getServerName());



}

// int ft_handle_post(Client& client)
// {

//     return 0;
// }

// int ft_handle_delet(Client& client)
// {

//     return 0;
// }

int ft_handle_get(Client& client,HttpRequest& req , ServerConfig&  config)
{
    std::string location;
    


    


    return 0;
}


void ft_handle_resource(Client& client,Config&  config)
{
    std::vector<ServerConfig> conf = config.getServers();
    HttpRequest req = client.parsed_req;

    int i=0;
    while(i< conf.size() && conf[i].getPort()!=req.port)
        i++;


    if(client.parsed_req.method=="GET")
    {
        ft_handle_get(client,req,conf[i]);
        return;
    }
    // else if(client.parsed_req.method=="POST")
    // {
    //     ft_handle_post(client);
    //     return;
    // }
    // else if(client.parsed_req.method=="DELET")
    // {
    //     ft_handle_delet(client);
    //     return;
    // }
    
    
    // ft_set_error(client, 404);
    return;
}