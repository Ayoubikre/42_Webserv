#include "../../inc/main.hpp"



/* **********************************************/
/*                                              */
/*               Constructor :                  */
/*                                              */
/* **********************************************/



Execution::Execution(Client& client, Config& conf): status(0),req(client.parsed_req),cgi_exc(false),cgi_intr("")
{
        // selecting the server :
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
    // {
    //     status=400;
    //     return;
    // }


            // validation of the req path :
    if(req.path.empty()||req.path[0]!='/')
    {
        status=400;
        return;
    }
    for(size_t i=0; i<req.path.size() ; i++)
    {
        if(req.path[i]=='\0')
        {
            status=400;
            return;
        }
    }



            //handle later , req path :

// No unsafe .. traversal	/../../etc/passwd	403
// Valid percent encoding, if not already checked by Dev 2	/test%ZZ	400



            // selecting the match location :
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
        return ;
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


            //creat the full path :
    if(!s_info._root.empty())
    {
        full_path=s_info._root + req.path;
    }


            // init the cgi variable :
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

    //do the req cons:
    
    rsp.status_code=status;
    rsp.body="";
    rsp.body_fd=-1;
    rsp.body_size=0;
}


/* **********************************************/
/*                                              */
/*           ft_handle_Post  :                  */
/*                                              */
/* **********************************************/

void Execution::ft_handle_Post()
{

}


/* **********************************************/
/*                                              */
/*             ft_handle_Get :                  */
/*                                              */
/* **********************************************/

void Execution::ft_handle_G_autoindex(struct stat& info)
{

}



void Execution::ft_handle_G_files(struct stat& info)
{
    int fd=open(full_path.c_str(), 'r');
    
    if(fd==-1)
    {
        if(errno==ENOENT || errno==ENOTDIR)
            status = 404;
        else if (errno == EACCES || errno == EPERM)
            status = 403;
        else
            status = 500;
        return ;
    }

    //build rsp:

    rsp.status_code=200;
    rsp.body_fd=fd;
    rsp.body_size=info.st_size;

}

void Execution::ft_handle_G_dir(struct stat& info)
{
    if(!s_info._index.empty())
    {
        if(ft_is_cgi()) // send s_info._index , mayby
            ft_handle_cgi();
        else{
            full_path=full_path+s_info._index;
            ft_handle_G_files(info); 
        }
        return;
    }

    if(s_info._autoindex)
    {
        ft_handle_G_autoindex(info);
    }
    else
    {
        status=403;
        return;
    }
}


void Execution::ft_handle_Get()
{
    // ft_validate_pathe2(); //valisdt safty of path  of root.

    if(cgi_exc)
    {
        // ft_handle_cgi();
        return ;
    }
    
    struct stat info;

    if(stat(full_path.c_str(), &info)==-1)
    {
        if(errno==ENOENT || errno==ENOTDIR)
            status = 404;
        else if (errno == EACCES || errno == EPERM)
            status = 403;
        else
            status = 500;
    }
    else
    {
        if(S_ISREG(info.st_mode))
        {
            ft_handle_G_files(info);
        }
        else if(S_ISDIR(info.st_mode))
        {
            ft_handle_G_dir(info);
        }
        else
            status = 403;
    }

    return ;
}



/* **********************************************/
/*                                              */
/*                  Response :                  */
/*                                              */
/* **********************************************/

void Execution::ft_set_rsp_err(Client& client)
{
    // set map content later;

    // std::map<std::string, std::string>::iterator itr= s_conf._errorPages.find(400);
    // if(itr!=s_conf._errorPages.end())
    // {
    //     ft_handle_files(itr->second);
    // }
    // else
    // {
    //     ft_handle_files(s_conf._errorPages[default]);
    // }

}



/* **********************************************/
/*                                              */
/*                  Resource :                  */
/*                                              */
/* **********************************************/

void Execution::ft_handle_resource(Client& client)
{

    if(status!=0)
    {   
        client.rsp.status_code=status;
        ft_set_rsp_err(client);
        return;
    }


    // if(req.method!="GET" && req.method!="POST" && req.method!="DELETE")
    // { //methode not allowd at all
    //     status = 501;
    //     ft_log("failed2 , status = " << status);
    //     return ;
    // }


    // int f=0; //methode not allowed in a location
    // for(size_t i = 0 ; i<s_info._methods.size();i++)
    // {
    //     if(req.method==s_info._methods[i])
    //         f=1; break;
    // }
    // if(!f)
    // {
    //     status = 405;
    //     ft_log("failed3 , status = " << status);
    //     return;
    // }

    // if(s_info._returnCode==301)
    // {
    //     status=s_info._returnCode;
    //     ft_log("redirct , status = " << status);
    //     ft_handle_Redirect();
    //     return;
    //     // handle the old_page response
    // }

    // if(req.method=="GET")
    // {
    //     ft_handle_Get();
    // }
    // else if(req.method=="POST")
    // {
    //     ft_handle_Post();
    // }
    // else
    // {
    //     ft_handle_Delete();
    // }

    // if(status!=200)
    // {
    //     ft_log("failed4 , status = " << status);
    //     return ;
    // }
    // else
    // {
    //     ft_log("success , status = " << status);
    //     return ;
    // }

}




/* **********************************************/
/*                                              */
/*                  Cgi part :                  */
/*                                              */
/* **********************************************/



bool Execution::ft_is_cgi()
{

    return false;
}

void Execution::ft_handle_cgi()
{

}


/* **********************************************/
/*                                              */
/*                    Later  :                  */
/*                                              */
/* **********************************************/


void Execution::ft_handle_Delete()
{

}

void Execution::ft_handle_Redirect()
{

}

