#include "inc/main.hpp"
#include "inc/cgi_io/Execution.hpp"

void	printLocation(const LocationConfig& location)
{
	const std::vector<std::string>& methods = location.getMethods();
	const std::map<std::string, std::string>& cgi = location.getCGI();
	size_t i;

	std::cout << "\tlocation " << location.getPath() << " {" << std::endl;

	std::cout << "\t\tmethods";
	i = 0;
	while (i < methods.size())
	{
		std::cout << " " << methods[i];
		i++;
	}
	std::cout << ";" << std::endl;

	if (!location.getRoot().empty())
		std::cout << "\t\troot " << location.getRoot() << ";" << std::endl;

	if (!location.getIndex().empty())
		std::cout << "\t\tindex " << location.getIndex() << ";" << std::endl;

	std::cout << "\t\tautoindex "
		<< (location.getAutoindex() ? "on" : "off")
		<< ";" << std::endl;

	std::cout << "\t\tupload_enable "
		<< (location.getUploadEnable() ? "on" : "off")
		<< ";" << std::endl;

	if (!location.getUploadStore().empty())
		std::cout << "\t\tupload_store "
			<< location.getUploadStore() << ";" << std::endl;

	if (location.getReturnCode() != 0)
	{
		std::cout << "\t\treturn "
			<< location.getReturnCode() << " "
			<< location.getReturnTarget()
			<< ";" << std::endl;
	}

	std::map<std::string, std::string>::const_iterator it;
	it = cgi.begin();
	while (it != cgi.end())
	{
		std::cout << "\t\tcgi_ext "
			<< it->first << " "
			<< it->second << ";"
			<< std::endl;
		++it;
	}

	std::cout << "\t}" << std::endl;
}

void	printConfig(const Config& config)
{
	const std::vector<ServerConfig>& servers = config.getServers();
	size_t i;

	i = 0;
	while (i < servers.size())
	{
		const ServerConfig& server = servers[i];

		std::cout << "server {" << std::endl;

		std::cout << "\tlisten "
			<< server.getPort() << ";" << std::endl;

		std::cout << "\thost "
			<< server.getHost() << ";" << std::endl;

		if (!server.getServerName().empty())
			std::cout << "\tserver_name "
				<< server.getServerName() << ";" << std::endl;

		std::cout << "\tclient_max_body_size "
			<< server.getClientMaxBodySize()
			<< " bytes;" << std::endl;

		const std::map<int, std::string>& errors =
			server.getErrorPages();

		std::map<int, std::string>::const_iterator error;
		error = errors.begin();
		while (error != errors.end())
		{
			std::cout << "\terror_page "
				<< error->first << " "
				<< error->second << ";"
				<< std::endl;
			++error;
		}

		const std::vector<LocationConfig>& locations =
			server.getLocations();

		size_t j = 0;
		while (j < locations.size())
		{
			std::cout << std::endl;
			printLocation(locations[j]);
			j++;
		}

		std::cout << "}" << std::endl;

		if (i + 1 < servers.size())
			std::cout << std::endl;

		i++;
	}
}

// static HttpRequest ft_make_fake_request()
// {
//     HttpRequest req;

//                 //get :

//     req.localHost = "0.0.0.0";
//     req.localPort = 8080;

//     req.method = "GET";
//     req.target = "/";
//     req.path = "/up";
//     req.queryString = "";
//     req.version = "HTTP/1.1";

//     req.headers["host"] = "localhost:8080";
//     req.headers["accept"] = "text/html";
//     req.headers["connection"] = "keep-alive";

//     req.contentLength = 0;
//     req.bodyFd = -1;


//                 // get cgi :

//     // req.localHost = "0.0.0.0";
//     // req.localPort = 8080;

//     // req.method = "GET";
//     // req.target = "/cgi/test.py?name=noctis&age=22";
//     // req.path = "/cgi/test.py";
//     // req.queryString = "name=noctis&age=22";
//     // req.version = "HTTP/1.1";

//     // req.headers["host"] = "localhost:8080";
//     // req.headers["accept"] = "text/html";
//     // req.headers["user-agent"] = "Manual-Test-Client";

//     // req.contentLength = 0;
//     // req.bodyFd = -1;


//                 //post :

//     // req.localHost = "0.0.0.0";
//     // req.localPort = 8080;

//     // req.method = "POST";
//     // req.target = "/upload";
//     // req.path = "/upload";
//     // req.queryString = "";
//     // req.version = "HTTP/1.1";

//     // req.headers["host"] = "localhost:8080";
//     // req.headers["content-type"] = "text/plain";
//     // req.headers["content-length"] = "28";

//     // req.contentLength = body.size();
//     // req.bodyFd = fd;



//                 //delet :

//     // req.localHost = "0.0.0.0";
//     // req.localPort = 8080;

//     // req.method = "DELETE";
//     // req.target = "/uploads/test.txt";
//     // req.path = "/uploads/test.txt";
//     // req.queryString = "";
//     // req.version = "HTTP/1.1";

//     // req.headers["host"] = "localhost:8080";
//     // req.headers["connection"] = "close";

//     // req.contentLength = 0;
//     // req.bodyFd = -1;


//     return req;
// }


int main(int ac, char **av)
{
	if (ac != 2){
		std::cerr << "Usage: ./webserv <config>" << std::endl;
		return 1;
	}

	try{
        Config  config(av[1]);
		ft_core(config);
		// Execution cgi(ft_make_fake_request(),config);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
