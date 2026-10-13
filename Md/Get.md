START: GET request received
          |
          v
1. Is the request valid?
          |
     +----+----+
     |         |
    NO        YES
     |         |
 Return error  v
           2. Find matching location
                  |
             +----+----+
             |         |
        Not found    Found
             |         |
          Return 404   v
                 3. Does location redirect?
                         |
                    +----+----+
                    |         |
                   YES        NO
                    |         |
             Return redirect  v
                       4. Is GET allowed?
                              |
                         +----+----+
                         |         |
                        NO        YES
                         |         |
                      Return 405  v
                           5. Resolve requested resource
                                      |
                                 +----+----+
                                 |         |
                              Not found   Found
                                 |         |
                              Return 404   v
                                 6. Is resource CGI?
                                            |
                                       +----+----+
                                       |         |
                                      YES        NO
                                       |         |
                                 Execute CGI     v
                                       |    7. Resource type?
                                       |         |
                                       |     +---+---+
                                       |     |       |
                                       |    File  Directory
                                       |     |       |
                                       |     v       v
                                       |  Read file 8. Is URI missing
                                       |     |       trailing slash?
                                       |     |       |
                                       |     |    YES -> Redirect
                                       |     |       |
                                       |     |      NO
                                       |     |       |
                                       |     |       v
                                       |     |  9. Index file exists?
                                       |     |       |
                                       |     |    +--+--+
                                       |     |    |     |
                                       |     |   YES    NO
                                       |     |    |     |
                                       |     | Serve   10. Autoindex on?
                                       |     | index       |
                                       |     |         +--+--+
                                       |     |         |     |
                                       |     |        YES    NO
                                       |     |         |     |
                                       |     |      Generate  Return
                                       |     |      listing   error
                                       |     |         |
                                       +-----+---------+
                                                     |
                                                     v
                                           Return resource result
                                                     |
                                                     v
                                          Dev 2 builds HTTP response
                                                     |
                                                     v
                                                    END