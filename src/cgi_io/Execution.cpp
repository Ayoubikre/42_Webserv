#include "../../inc/cgi_io/Execution.hpp"
#include <stdexcept>

Execution::Execution(HttpRequest parsed_req, Config& conf): status(0),req(parsed_req)
{
    // Execution constructor
    // |
    // ├── Select server
    // ├── Validate req.path
    // ├── Match longest location
    // ├── Build full_path
    // ├── Detect CGI
    // └── Save error status if needed
    //           |
    //           v
    //    ft_handle_resource()

    int f=0;
    for(size_t i=0; i<conf._servers.size();i++)
    { 
        // check host name later too, not jsut ports
        if(conf._servers[i]._port==req.localPort)
        {
            f=1;
            s_conf=conf._servers[i];
            break;
        }
    }
    if(f==0) //default or an error, that for later dx 
        s_conf=conf._servers[0];
    // if(f==0)
    //     throw std::runtime_error("error 1");



    std::string tmp;
    std::string tmp_path;

    // ft_log("--------- " << s_conf._locations.size() << " ---------\n");
    // ft_log("req_path : " << req.path);
    // ft_log("-------------------------------");

    for(size_t i=0;i<s_conf._locations.size(); i++)
    {
        size_t x=0;
        size_t y=0;

        while(x<s_conf._locations[i]._path.size() && y<req.path.size() && s_conf._locations[i]._path[x]==req.path[y])
        {
            x++;y++;
        }

        if(x==s_conf._locations[i]._path.size())
        {
            if(s_conf._locations[i]._path=="/" && tmp_path.size()<2) // fix the edge case of / if the confige file was not order corctly 
            {
                tmp_path=s_conf._locations[i]._path;
            }
            else if(y==req.path.size() || req.path[y]=='/')
            {
                tmp_path=s_conf._locations[i]._path;
            }

            if (tmp_path.size() > tmp.size())// fix the edge case whre it dont update if it match / first that it match /xxxxx caus they have same numberof slashs
            {
                tmp = tmp_path;
            }
        }
        else
        {
            // ft_log("--------- " << i << " ---------");
            // ft_log("Failed ? : ");
            // ft_log("conf : " << s_conf._locations[i]._path);
            // ft_log("tmp_path : " << tmp_path);
            // ft_log("tmp : " << tmp);
            // ft_log("-------------------------------");
            continue;
        }
        
        // ft_log("--------- " << i << " ---------");
        // ft_log("conf : " << s_conf._locations[i]._path);
        // ft_log("tmp_path : " << tmp_path);
        // ft_log("tmp : " << tmp);
        // ft_log("-------------------------------");

        tmp_path="";
    }
    if(s_conf._locations.empty() || tmp=="")
    {
        status=404;
        throw std::runtime_error("error 2"); //remove later
    }

        // ft_log("\n-------------------------------");
        // ft_log("Finale ");
        // ft_log("tmp_path : " << tmp_path);
        // ft_log("tmp : " << tmp);
        // ft_log("-------------------------------");

    for(size_t i=0;i<s_conf._locations.size(); i++)
    {
        if(tmp==s_conf._locations[i]._path)
            s_info=s_conf._locations[i];
    }

    // ft_log(">> "<<s_info._path);
    // ft_log(">> "<<s_info._root);

    if(!s_info._root.empty())
    {
        full_path=s_info._root + req.path;
    }

    cgi_exc =false;
    cgi_intr = "";

    if(!s_info._cgi.empty())
    {
        size_t pos = full_path.find_last_of('.');
        if (pos != std::string::npos)
        {
            std::string tmp_cgi=full_path.substr(pos);
            size_t pos2 = tmp_cgi.find_first_of('/');
            if (pos2 != std::string::npos)
            {
                tmp_cgi=tmp_cgi.substr(0,pos2);
            }
            std::map<std::string, std::string>::const_iterator it =
                s_info._cgi.find(tmp_cgi);

            if (it != s_info._cgi.end())
            {
                cgi_exc = true;
                cgi_intr = it->second;
            }
        }
    }
    ft_log("work , s = " << status);
}
