#include "../../inc/main.hpp"


int ft_handle_post(Client& client)
{

    return 0;
}

int ft_handle_delet(Client& client)
{

    return 0;
}

int ft_handle_get(Client& client,Config&  config)
{
    HttpRequest req = client.parsed_req;
    

    


    return 0;
}

void ft_handle_resource(Client& client,Config&  config)
{
    if(client.parsed_req.method=="GET")
    {
        ft_handle_get(client,config);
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