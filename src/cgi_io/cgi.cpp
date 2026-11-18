#include "../../inc/main.hpp"


/* **********************************************/
/*                                              */
/*                  Cgi part :                  */
/*                                              */
/* **********************************************/

int Execution::ft_cgi_init()
{
    std::vector<std::string> tmp_1=ft_split(full_path,'/');
    
    cgi_req_dir.clear();
    cgi_req_file.clear();

    for(size_t i=0; i<tmp_1.size();i++)
    {
        if(i==tmp_1.size()-1)
            cgi_req_file=tmp_1[i];
        else
        {
            cgi_req_dir+=tmp_1[i];
            cgi_req_dir+="/";
        }
    }
    if(cgi_req_dir.empty())
        cgi_req_dir=".";
    if(cgi_req_file.empty())
        return -1;
    
    return 0;
}
int Execution::ft_cgi_handle_path()
{
    struct stat info;

    if(cgi_path.empty() || cgi_path[0]!='/')
        return -1;
    
    if(stat(cgi_path.c_str(), &info)==-1 || !S_ISREG(info.st_mode))
        return -1;
    
    if(access(cgi_path.c_str(), X_OK)==-1)
        return -1;
    
    return 0;
}

int Execution::ft_cgi_build_env()
{
    cgi_env_1.clear();
    cgi_env_1.push_back("GATEWAY_INTERFACE=CGI/1.1");
    cgi_env_1.push_back("REQUEST_METHOD="+req.method);
    cgi_env_1.push_back("QUERY_STRING="+req.queryString);
    
    std::map<std::string, std::string>::iterator it = req.headers.find("content-type");
    if(it != req.headers.end())
        cgi_env_1.push_back("CONTENT_TYPE=" + it->second);    cgi_env_1.push_back("SCRIPT_NAME="+cgi_req_path);

    if(!req.body.empty() ||
        req.headers.find("content-length") != req.headers.end() ||
        req.headers.find("transfer-encoding") != req.headers.end())
    {
        cgi_env_1.push_back("CONTENT_LENGTH=" + ft_to_string(req.body.size()));
    }

    cgi_env_1.push_back("SERVER_NAME="+req.host);
    cgi_env_1.push_back("SERVER_PORT="+ft_to_string(req.localPort));
    cgi_env_1.push_back("SERVER_PROTOCOL="+req.version);
    cgi_env_1.push_back("SERVER_SOFTWARE=webserv/1.0");
    cgi_env_1.push_back("REQUEST_URI="+req.target);
    cgi_env_1.push_back("PATH_INFO=");
    cgi_env_1.push_back("PATH=/usr/bin:/bin");

    // cgi_env_1.push_back("REMOTE_ADDR="+); we need ip addrese from dev1 accepet() function.

    return 0;
}


// int Execution::ft_cgi_handle_path()
// {
    
// }

void Execution::ft_handle_cgi(Client& client)
{
    if(ft_cgi_init()==-1)
    {
        ft_handle_error(client, 500);
        return;
    }

    if(ft_cgi_handle_path()==-1)
    {
        ft_handle_error(client, 500);
        return;
    }

    if(ft_cgi_build_env()==-1)
    {
        ft_handle_error(client, 500);
        return;
    }



    return;
}
