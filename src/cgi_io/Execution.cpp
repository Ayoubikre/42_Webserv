#include "../../inc/main.hpp"

/* **********************************************/
/*                                              */
/*               Constructor :                  */
/*                                              */
/* **********************************************/

Execution::Execution(Client& client):
        status(0),
        req(client.parsed_req),
        cgi_exc(false),
        cgi_path("")
{    
    client.rsp.status_code=status;
    client.rsp.body.clear();
    client.rsp.headers.clear();
    client.rsp.body_fd=-1;
    client.rsp.body_size=0;
}

/* **********************************************/
/*                                              */
/*                    Init :                    */
/*                                              */
/* **********************************************/

int Execution::ft_select_server(Config& conf)
{
    int f=-1;
    size_t i=0;

    while(i<conf._servers.size())
    { 
        if(conf._servers[i]._port==req.localPort )
        {
            if(conf._servers[i]._host==req.localHost)
            {
                s_conf=conf._servers[i];
                return 0;
            }
            if(conf._servers[i]._host=="0.0.0.0" && f==-1)
                f = i;         
        }
        i++;
    }

    if(f != -1)
    {
        s_conf=conf._servers[f];
        return 0;
    }

    return -1;
}

int Execution::ft_validate_path()
{
    if(req.path.empty()||req.path[0]!='/')
    {
        status=400;
        return -1;
    }
    for(size_t i=0; i<req.path.size() ; i++)
    {
        if(req.path[i]=='\0')
        {
            status=400;
            return -1;
        }
    }

    std::vector<std::string> tmp_1=ft_split(req.path, '/');
    std::vector<std::string> tmp_2 ;

    bool ff=(tmp_1.back().empty() || tmp_1.back()=="." || tmp_1.back()=="..");

    for(size_t i=0;i<tmp_1.size();i++)
    {
        if(tmp_1[i].empty() || tmp_1[i]==".")
            continue;
        else if(tmp_1[i]=="..")
        {
            if(tmp_2.empty())
            {
                status=403;
                return -1;
            }
            else 
                tmp_2.pop_back();
        }
        else
            tmp_2.push_back(tmp_1[i]);
    }

    req.path.clear();
    for(size_t i=0;i<tmp_2.size();i++)
    {
        req.path += "/";
        req.path += tmp_2[i];
    }

    if(tmp_2.empty() || ff)
    {
        req.path+="/";
    }

    return 0;
}

int Execution::ft_select_location()
{
    std::string tmp;
    std::string tmp_path;

    for(size_t i=0;i<s_conf._locations.size(); i++)
    {
        std::string P_location = s_conf._locations[i]._path;
        size_t x=0;
        size_t y=0;

        while( x < P_location.size() 
            && y < req.path.size() 
            && P_location[x] == req.path[y])
        {
            x++;y++;
        }

        if(x==P_location.size())
        {
            if( y==req.path.size()
                || P_location[P_location.size()-1]=='/'
                || req.path[y]=='/')
            {
                tmp_path=P_location;
            }

            if (tmp_path.size() > tmp.size())// fix the edge case whre it dont update if it match / first that it match /xxxxx caus they have same numberof slashs
            {
                tmp = tmp_path;
            }
        }
        else
            continue;

        tmp_path="";
    }
    if(s_conf._locations.empty() || tmp=="")
    {
        status=404;
        return -1;
    }

    for(size_t i=0;i<s_conf._locations.size(); i++)
    {
        if(tmp==s_conf._locations[i]._path)
            s_location=s_conf._locations[i];
    }

    return 0;
}

int Execution::ft_validate_methods()
{
    if(req.method!="GET" && req.method!="POST" && req.method!="DELETE")
    {
        status = 501;
        return -1;
    }

    size_t i = 0;
    while(i<s_location._methods.size())
    {
        if(req.method==s_location._methods[i])
            break;
        i++;
    }
    if(i==s_location._methods.size())
    {
        status = 405;
        return -1;
    }

    return 0;
}

void Execution::ft_resolve_full_path()
{
    // if(s_location._root.empty()) //should be done in config parsing
    // {
    //     status=500;
    //     return -1;
    // }

    full_path=s_location._root + req.path;


    // redo later , till i confirmed the implentation of subject vs nginx

// Nginx supports both behaviors:
// Directive	Configuration	Result
// root	root www;	www/uploads/photo.png
// alias	alias www/uploads/;	www/uploads/photo.png    

    return;
}

void Execution::ft_init_cgi_var()
{
    cgi_exc = false;
    cgi_path.clear();

    if(!s_location._cgi.empty())
    {
        std::vector<std::string> tmp=ft_split(full_path, '.');

        if (tmp.size() < 2)
            return;

        std::map<std::string, std::string>::iterator itr= s_location._cgi.find("."+tmp.back());

        if(itr!=s_location._cgi.end())
        {
            cgi_exc = true;
            cgi_path = itr->second;
        }
    }

    return;
}

int Execution::ft_handle_path(std::string t, int f)
{
    int fd=-1;
    struct stat info;
    std::vector<std::string> tmp_1=ft_split(t, '/');
    std::string tmp_3="";

    if(t.empty())
    {
        status=500;
        return -1;
    }

    for(size_t i=0; i<tmp_1.size();i++)
    {
        if(i==0 && tmp_1[i].empty())
        {
            tmp_3="/";
        }
        else if(i==0 && !tmp_1[i].empty())
        {
            tmp_3=tmp_1[i];
        }
        else
        {
            if (tmp_3[tmp_3.size() - 1] != '/')
                tmp_3 += "/";
            tmp_3 += tmp_1[i];
        }
            

        if(i==tmp_1.size()-1) // last file
        {  
            if(f) //post case
                return 0;

            if (stat(tmp_3.c_str(), &info) == -1)
            {
                if (errno == ENOENT || errno == ENOTDIR)
                    status = 404;
                else if (errno == EACCES || errno == EPERM || errno == ELOOP)
                    status = 403;
                else
                    status = 500;

                return -1;
            }
            if (!S_ISREG(info.st_mode) && !S_ISDIR(info.st_mode))
            {
                status=403;
                return -1;
            }

            fd=open(tmp_3.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
        }
        else
        {
            fd=open(tmp_3.c_str(), O_RDONLY | O_NOFOLLOW |  O_NONBLOCK | O_DIRECTORY);
        }

        if(fd==-1)
        {
            if (errno == ENOENT || errno == ENOTDIR)
                status = 404;
            else if (errno == EACCES || errno == EPERM || errno == ELOOP)
                status = 403;
            else
                status = 500;

            return -1;
        }
        else
            close(fd);
    }

    return 0;
}

/* **********************************************/
/*                                              */
/*                  Resource :                  */
/*                                              */
/* **********************************************/

void Execution::ft_handle_resource(Client& client, Config& conf)
{
    if(ft_select_server(conf)==-1)
    {
        ft_handle_error_2(client, 500);
        return;
    }

    if(ft_validate_path()==-1)
    {
        ft_handle_error(client,status);
        return;
    }

    if(ft_select_location()==-1)
    {
        ft_handle_error(client,status);
        return;
    }

    if(ft_validate_methods()==-1)
    {
        ft_handle_error(client,status);
        return;
    }

    {
        ft_resolve_full_path();
        ft_init_cgi_var();
    }
    

    if(s_location._returnCode!=0)
    {
        ft_handle_Redirect(client);
    }
    else if(req.method=="GET")
    {
        ft_handle_Get(client);
    }
    else if(req.method=="POST")
    {
        ft_handle_Post(client);
    }
    else if(req.method=="DELETE")
    {
        ft_handle_Delete(client);
    }
    else
    {
        ft_handle_error(client,500);
    }

    return;
}


/* **********************************************/
/*                                              */
/*             ft_handle_Get :                  */
/*                                              */
/* **********************************************/

void Execution::ft_handle_G_autoindex(Client& client)
{
    DIR *t=opendir(full_path.c_str());
    if(!t)
    {
        if (errno == ENOENT || errno == ENOTDIR)
            status = 404;
        else if (errno == EACCES || errno == EPERM)
            status = 403;
        else
            status = 500;
        ft_handle_error(client);
        return;
    }

    struct dirent *t2;
    std::ostringstream ss;

    ss << "<html><body><h1>Index of "
        << req.path
        << "</h1><ul>";

    while ((t2 = readdir(t)) != NULL)
    {
        std::string name = t2->d_name;

        if (name == "." || name == "..")
            continue;
            
        //do later "5. Escape filenames before adding them to HTML"
        ss << "<li><a href=\""
           <<  name
           << "\">"
           << name
           << "</a></li>";
    }
    ss  <<"</ul> </body> </html>";

    client.rsp.body=ss.str();

    if (client.rsp.body_fd != -1)
        close(client.rsp.body_fd);
    client.rsp.body_fd=-1;

    client.rsp.status_code=200;

    client.rsp.body_size=client.rsp.body.size();

    client.rsp.headers["Content-Type"] = "text/html";
    client.rsp.headers["Content-Length"]=ft_to_string(client.rsp.body_size);

    closedir(t);
    return;
}
    

void Execution::ft_handle_G_files(Client& client, struct stat& info)
{
    int fd=open(full_path.c_str(), O_RDONLY);    
    if(fd==-1)
    {
        if(errno==ENOENT || errno==ENOTDIR)
            status = 404;
        else if (errno == EACCES || errno == EPERM)
            status = 403;
        else
            status = 500;
        ft_handle_error(client);
        return ;
    }

    if(client.rsp.body_fd!=-1)
        close(client.rsp.body_fd);
    client.rsp.body_fd=fd;
    
    client.rsp.status_code=200;
    
    client.rsp.body="";
    client.rsp.body_size=info.st_size;

    // need to redo this later to have all the types included like    .js / .css / .....
    client.rsp.headers["Content-Type"] = "text/html";
    // client.rsp.headers["Content-Type"] = ft_get_type(full_path);

    client.rsp.headers["Content-Length"]=ft_to_string(client.rsp.body_size);
}


void Execution::ft_handle_G_dir(Client& client)
{
    struct stat info;
    
    if(!s_location._index.empty())
    {
        full_path+="/";
        full_path+=s_location._index;

            if(stat(full_path.c_str(), &info)==-1)
            {
                if (errno == EACCES || errno == EPERM)
                    status = 403;
                else
                    status = 500;
                ft_handle_error(client);
            }
            else
            {
                if(S_ISREG(info.st_mode))
                    ft_handle_G_files(client, info);
            }
            
        return;
    }
    
    if(s_location._autoindex)
    {
        ft_handle_G_autoindex(client);
    }
    else
    {
        status=403;
        ft_handle_error(client);
    }
    return;
}


void Execution::ft_handle_Get(Client& client)
{
    if(cgi_exc)
    {
        ft_handle_cgi();
        return ;
    }
    
    if(ft_handle_path(full_path, 0)==-1)
    {
        ft_handle_error(client,status);
        return;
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
        ft_handle_error(client, status);
        return;
    }
    else
    {
        if(S_ISREG(info.st_mode))
        {
            ft_handle_G_files(client, info);
        }
        else if(S_ISDIR(info.st_mode))
        {
            ft_handle_G_dir(client);
        }
        else
        {
            ft_handle_error(client,403);
        }
    }

    return ;
}


/* **********************************************/
/*                                              */
/*             ft_handle_Post :                 */
/*                                              */
/* **********************************************/

void Execution::ft_handle_Post(Client& client)
{
    // ft_validate_pathe2(); //valisdt safty of path  of root.

    if(cgi_exc)
    {
        // ft_handle_cgi()
        return;
    }

    if(!s_location._uploadEnable)
    {
        status=403;
        ft_handle_error(client);
        return;
    }

    std::map<std::string, std::string>::iterator itr=req.headers.find("content-type");
    if(itr!=req.headers.end())
    {
        if (itr->second.find("multipart/form-data") == 0)
        {
            status=415;
            ft_handle_error(client);
            return;
        }
    }

    // do later: filnemae probided  or no in req.path
    // do later: chek ifparent die do exist withe stat 

    int fd=open(full_path.c_str(),O_WRONLY | O_CREAT | O_EXCL, 0644);
    if(fd==-1)
    {
        if (errno == EEXIST)
            status = 409;
        else if(errno==ENOENT || errno==ENOTDIR)
            status = 404;
        else if (errno == EACCES || errno == EPERM)
            status = 403;
        else
            status = 500;
        ft_handle_error(client);
        return ;
    }

    size_t count=0;
    while(count<req.contentLength)
    {
        ssize_t n=write(fd, req.body.data()+count,req.contentLength-count);
        if(n==-1)
        {
            if (errno == EINTR)
                continue;
            close(fd);
            std::remove(full_path.c_str());
            status=500;
            ft_handle_error(client);
            return;
        }
        if(n==0)
        {
            close(fd);
            std::remove(full_path.c_str());
            status=500;
            ft_handle_error(client);
            return;
        }
        count+=n;
    }

    if (close(fd) == -1)
    {
        status = 500;
        ft_handle_error(client);
        return;
    }

    client.rsp.status_code=201;

    if (client.rsp.body_fd != -1)
        close(client.rsp.body_fd);
    client.rsp.body_fd=-1;

    client.rsp.body.clear();
    client.rsp.body_size=0;

    client.rsp.headers["Location"] = req.path;
    client.rsp.headers["Content-Length"] = "0";
}


/* **********************************************/
/*                                              */
/*           ft_handle_Delete :                 */
/*                                              */
/* **********************************************/

void Execution::ft_handle_Delete(Client& client)
{
    // ft_validate_pathe2(); //valisdt safty of path  of root.

    struct stat info;

    if(stat(full_path.c_str(), &info)==-1)
    {
        if(errno==ENOENT || errno==ENOTDIR)
            status = 404;
        else if (errno == EACCES || errno == EPERM)
            status = 403;
        else
            status = 500;
        ft_handle_error(client);
        return;
    }
    
    if (!S_ISREG(info.st_mode))
    {
        status = 403;
        ft_handle_error(client);
        return;
    }

    if (std::remove(full_path.c_str()) == -1)
    {
        if (errno == ENOENT || errno == ENOTDIR)
            status = 404;
        else if (errno == EACCES || errno == EPERM)
            status = 403;
        else
            status = 500;

        ft_handle_error(client);
        return;
    }

    client.rsp.status_code = 204;

    if (client.rsp.body_fd != -1)
        close(client.rsp.body_fd);
    client.rsp.body_fd = -1;

    client.rsp.body.clear();
    client.rsp.headers.clear();
    
    client.rsp.body_size = 0;

    return;
}


/* **********************************************/
/*                                              */
/*                   Errors :                   */
/*                                              */
/* **********************************************/

int Execution::ft_error_1(Client& client)
{
    struct stat info;

    std::map<int, std::string>::iterator itr=s_conf._errorPages.find(status);

    if(itr!=s_conf._errorPages.end())
    {
        if(stat(itr->second.c_str(),&info)==0 && S_ISREG(info.st_mode))
        {
            int fd=open(itr->second.c_str(), O_RDONLY);
            if(fd!=-1)
            {
                if(client.rsp.body_fd!=-1)
                    close(client.rsp.body_fd);
                client.rsp.body_fd=fd;
                client.rsp.body.clear();
                client.rsp.body_size=info.st_size;
                client.rsp.headers["Content-Length"]=ft_to_string(info.st_size);

                return 1;
            }
        }
    }
    return 0;
}

void Execution::ft_error_2(Client& client)
{
    std::stringstream ss;
    ss << "<html><body><h1>"
       << client.rsp.status_code
       << "Error" // change it later to custome msg
       << "</h1></body></html>";

    if(client.rsp.body_fd!=-1)
        close(client.rsp.body_fd);
    client.rsp.body_fd=-1;

    client.rsp.body=ss.str();
    client.rsp.body_size=client.rsp.body.size();

    client.rsp.headers["Content-Length"]=ft_to_string(client.rsp.body_size);

    return;
}

void Execution::ft_handle_error(Client& client, int s)
{
    client.rsp.status_code=s;

    client.rsp.headers["Content-Type"] = "text/html";
    if(status==405)
    {
        std::string tmp;
        for(size_t i=0; i< s_location._methods.size();i++)
        {
            tmp+=s_location._methods[i];
            if(i<s_location._methods.size()-1)
                tmp+=", ";
        }
        client.rsp.headers["Allow"] = tmp;
    }

    if(ft_error_1(client))
        return ;
    ft_error_2(client);
}

void Execution::ft_handle_error_2(Client& client, int s)
{
    client.rsp.status_code=s;
    client.rsp.headers["Content-Type"] = "text/html";

    ft_error_2(client);
}


/* **********************************************/
/*                                              */
/*                 Redirect :                   */
/*                                              */
/* **********************************************/

void Execution::ft_handle_Redirect(Client& client)
{
    client.rsp.status_code=s_location._returnCode;

    client.rsp.headers["Location"] = s_location._returnTarget;
    client.rsp.headers["Content-Length"]="0";

    if(client.rsp.body_fd!=-1)
        close(client.rsp.body_fd);
    client.rsp.body_fd=-1;

    client.rsp.body="";
    client.rsp.body_size=0;
    
    return;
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

    return;
}


/* **********************************************/
/*                                              */
/*                  helpers :                   */
/*                                              */
/* **********************************************/

std::vector<std::string>	Execution::ft_split(const std::string& str, char del) const{
	std::vector<std::string>	res;
	size_t						start;
	size_t						pos;
	
	start = 0;
	while (true){
		pos = str.find(del, start);
		if (pos == std::string::npos){
			res.push_back(str.substr(start));
			break;
		}
		res.push_back(str.substr(start, pos - start));
		start = pos + 1;
	}
	return res;
}

std::string	Execution::ft_to_lower(const std::string& str) const{
	std::string	result;

	result = str;
    for (size_t i = 0; i < result.size(); i++)
    {
        if (result[i] >= 'A' && result[i] <= 'Z')
            result[i] = result[i] + ('a' - 'A');
    }
	return result;
}