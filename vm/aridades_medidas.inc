/* GERADO por scripts/mede_aridades.pr — NAO edite a mao.
 *
 * Por nativo: dono, membro, o nome que a frase de quantidade usa, a lista
 * de nomes de parametro (0 = nao aceita nome), quantos argumentos aceita
 * (minimo, maximo; -1 = sem teto) e a frase com que recusa UM argumento de
 * cada tipo basico, na ordem int flo str list tup dict byte bool Null
 * (0 = aceita). MEDIDO: o script chama o nativo. Ordenado por (dono,
 * membro) em ordem de bytes: vm/ps_retornos.c faz bsearch.
 *
 * Cada texto e uma POSICAO em AR_TEXTO (0 = NULL), nao um ponteiro:
 * ponteiro em dado inicializado e relocacao em toda partida do binario.
 *
 *     jinga scripts/mede_aridades.pr
 */
static const char AR_TEXTO[] =
    "\0"
    "CorsConfig\0"
    "local\0"
    "options\0"
    "subset=Null\0"
    "origins\0"
    "permiser\0"
    "DbConnection\0"
    "close\0"
    "commit\0"
    "cursor\0"
    "DbCursor\0"
    "execute() argument 1 must be str, not int\0"
    "execute() argument 1 must be str, not flo\0"
    "execute() argument 1 must be str, not list\0"
    "execute() argument 1 must be str, not tup\0"
    "execute() argument 1 must be str, not dict\0"
    "execute() argument 1 must be str, not byte\0"
    "execute() argument 1 must be str, not bool\0"
    "execute() argument 1 must be str, not Null\0"
    "execute\0"
    "sql,params=()\0"
    "fetchall\0"
    "fetchmany\0"
    "size=1\0"
    "fetchone\0"
    "'int' object is not callable\0"
    "rowcount\0"
    "delete() argument 1 must be str, not int\0"
    "delete() argument 1 must be str, not flo\0"
    "delete() argument 1 must be str, not list\0"
    "delete() argument 1 must be str, not tup\0"
    "delete() argument 1 must be str, not dict\0"
    "delete() argument 1 must be str, not byte\0"
    "delete() argument 1 must be str, not bool\0"
    "delete() argument 1 must be str, not Null\0"
    "Jinker\0"
    "delete\0"
    "path,auth=Null,middleware=Null,model=Null\0"
    "get() argument 1 must be str, not int\0"
    "get() argument 1 must be str, not flo\0"
    "get() argument 1 must be str, not list\0"
    "get() argument 1 must be str, not tup\0"
    "get() argument 1 must be str, not dict\0"
    "get() argument 1 must be str, not byte\0"
    "get() argument 1 must be str, not bool\0"
    "get() argument 1 must be str, not Null\0"
    "get\0"
    "middleware\0"
    "'str' object is not callable\0"
    "name\0"
    "patch() argument 1 must be str, not int\0"
    "patch() argument 1 must be str, not flo\0"
    "patch() argument 1 must be str, not list\0"
    "patch() argument 1 must be str, not tup\0"
    "patch() argument 1 must be str, not dict\0"
    "patch() argument 1 must be str, not byte\0"
    "patch() argument 1 must be str, not bool\0"
    "patch() argument 1 must be str, not Null\0"
    "patch\0"
    "post() argument 1 must be str, not int\0"
    "post() argument 1 must be str, not flo\0"
    "post() argument 1 must be str, not list\0"
    "post() argument 1 must be str, not tup\0"
    "post() argument 1 must be str, not dict\0"
    "post() argument 1 must be str, not byte\0"
    "post() argument 1 must be str, not bool\0"
    "post() argument 1 must be str, not Null\0"
    "post\0"
    "put() argument 1 must be str, not int\0"
    "put() argument 1 must be str, not flo\0"
    "put() argument 1 must be str, not list\0"
    "put() argument 1 must be str, not tup\0"
    "put() argument 1 must be str, not dict\0"
    "put() argument 1 must be str, not byte\0"
    "put() argument 1 must be str, not bool\0"
    "put() argument 1 must be str, not Null\0"
    "put\0"
    "route() argument 1 must be str, not int\0"
    "route() argument 1 must be str, not flo\0"
    "route() argument 1 must be str, not list\0"
    "route() argument 1 must be str, not tup\0"
    "route() argument 1 must be str, not dict\0"
    "route() argument 1 must be str, not byte\0"
    "route() argument 1 must be str, not bool\0"
    "route() argument 1 must be str, not Null\0"
    "route\0"
    "path,methods=Null,auth=Null,middleware=Null,model=Null\0"
    "static_folder\0"
    "static_url\0"
    "JinkerResponse\0"
    "cookie\0"
    "nome,valor,path=\"/\",max_age=Null,httponly=True,secure=False,samesite=\"Lax\",domain=Null\0"
    "header\0"
    "key,value\0"
    "html\0"
    "text,status=Null\0"
    "Object of type byte is not JSON serializable\0"
    "json\0"
    "data,status=Null\0"
    "send\0"
    "text,status=Null,content_type=Null\0"
    "'flo' object cannot be interpreted as an integer\0"
    "'str' object cannot be interpreted as an integer\0"
    "'list' object cannot be interpreted as an integer\0"
    "'tup' object cannot be interpreted as an integer\0"
    "'dict' object cannot be interpreted as an integer\0"
    "'byte' object cannot be interpreted as an integer\0"
    "'Null' object cannot be interpreted as an integer\0"
    "status\0"
    "code\0"
    "status_code\0"
    "attach() argument 1 must be str, not int\0"
    "attach() argument 1 must be str, not flo\0"
    "attach() argument 1 must be str, not list\0"
    "attach() argument 1 must be str, not tup\0"
    "attach() argument 1 must be str, not dict\0"
    "attach() argument 1 must be str, not byte\0"
    "attach() argument 1 must be str, not bool\0"
    "attach() argument 1 must be str, not Null\0"
    "MailMessage\0"
    "attach\0"
    "arquivo_ou_caminho\0"
    "body() argument 1 must be str, not int\0"
    "body() argument 1 must be str, not flo\0"
    "body() argument 1 must be str, not list\0"
    "body() argument 1 must be str, not tup\0"
    "body() argument 1 must be str, not dict\0"
    "body() argument 1 must be str, not byte\0"
    "body() argument 1 must be str, not bool\0"
    "body() argument 1 must be str, not Null\0"
    "body\0"
    "conteudo,is_html=False\0"
    "fromAddress() argument 1 must be str, not int\0"
    "fromAddress() argument 1 must be str, not flo\0"
    "fromAddress() argument 1 must be str, not list\0"
    "fromAddress() argument 1 must be str, not tup\0"
    "fromAddress() argument 1 must be str, not dict\0"
    "fromAddress() argument 1 must be str, not byte\0"
    "fromAddress() argument 1 must be str, not bool\0"
    "fromAddress() argument 1 must be str, not Null\0"
    "fromAddress\0"
    "endereco\0"
    "get_as_string\0"
    "subject() argument 1 must be str, not int\0"
    "subject() argument 1 must be str, not flo\0"
    "subject() argument 1 must be str, not list\0"
    "subject() argument 1 must be str, not tup\0"
    "subject() argument 1 must be str, not dict\0"
    "subject() argument 1 must be str, not byte\0"
    "subject() argument 1 must be str, not bool\0"
    "subject() argument 1 must be str, not Null\0"
    "subject\0"
    "titulo\0"
    "toAddress() argument 1 must be str, not int\0"
    "toAddress() argument 1 must be str, not flo\0"
    "toAddress() argument 1 must be str, not list\0"
    "toAddress() argument 1 must be str, not tup\0"
    "toAddress() argument 1 must be str, not dict\0"
    "toAddress() argument 1 must be str, not byte\0"
    "toAddress() argument 1 must be str, not bool\0"
    "toAddress() argument 1 must be str, not Null\0"
    "toAddress\0"
    "MailReader\0"
    "id\0"
    "conn() argument 1 must be str, not int\0"
    "conn() argument 1 must be str, not flo\0"
    "conn() argument 1 must be str, not list\0"
    "conn() argument 1 must be str, not tup\0"
    "conn() argument 1 must be str, not dict\0"
    "conn() argument 1 must be str, not byte\0"
    "conn() argument 1 must be str, not bool\0"
    "conn() argument 1 must be str, not Null\0"
    "conn\0"
    "host,port=Null,tls=False\0"
    "login\0"
    "usuario,senha\0"
    "search\0"
    "criterion_type=\"ALL\",term=Null,limit=Null,include_body=False\0"
    "select\0"
    "folder=\"INBOX\",readonly=True\0"
    "MailServer\0"
    "quit\0"
    "to_or_msg,subject=Null,body=Null,html=False\0"
    "Parsing\0"
    "Arrayformatt\0"
    "value,to_type=Null\0"
    "JSONformatt\0"
    "TransientValue\0"
    "Tuplasformatt\0"
    "boolean\0"
    "floating\0"
    "integer\0"
    "string\0"
    "findall() argument 1 must be str, not int\0"
    "findall() argument 1 must be str, not flo\0"
    "findall() argument 1 must be str, not list\0"
    "findall() argument 1 must be str, not tup\0"
    "findall() argument 1 must be str, not dict\0"
    "findall() argument 1 must be str, not byte\0"
    "findall() argument 1 must be str, not bool\0"
    "findall() argument 1 must be str, not Null\0"
    "Pattern\0"
    "findall\0"
    "match() argument 1 must be str, not int\0"
    "match() argument 1 must be str, not flo\0"
    "match() argument 1 must be str, not list\0"
    "match() argument 1 must be str, not tup\0"
    "match() argument 1 must be str, not dict\0"
    "match() argument 1 must be str, not byte\0"
    "match() argument 1 must be str, not bool\0"
    "match() argument 1 must be str, not Null\0"
    "fullmatch\0"
    "match\0"
    "pattern\0"
    "search() argument 1 must be str, not int\0"
    "search() argument 1 must be str, not flo\0"
    "search() argument 1 must be str, not list\0"
    "search() argument 1 must be str, not tup\0"
    "search() argument 1 must be str, not dict\0"
    "search() argument 1 must be str, not byte\0"
    "search() argument 1 must be str, not bool\0"
    "search() argument 1 must be str, not Null\0"
    "split() argument 1 must be str, not int\0"
    "split() argument 1 must be str, not flo\0"
    "split() argument 1 must be str, not list\0"
    "split() argument 1 must be str, not tup\0"
    "split() argument 1 must be str, not dict\0"
    "split() argument 1 must be str, not byte\0"
    "split() argument 1 must be str, not bool\0"
    "split() argument 1 must be str, not Null\0"
    "split\0"
    "string,maxsplit=0\0"
    "sub\0"
    "repl,string,count=Null\0"
    "PoolConnection\0"
    "rollback\0"
    "PoolCursor\0"
    "executemany\0"
    "sql,params\0"
    "lastrowid\0"
    "PoolFile\0"
    "bytes\0"
    "copy() argument 1 must be str, not int\0"
    "copy() argument 1 must be str, not flo\0"
    "copy() argument 1 must be str, not list\0"
    "copy() argument 1 must be str, not tup\0"
    "copy() argument 1 must be str, not dict\0"
    "copy() argument 1 must be str, not byte\0"
    "copy() argument 1 must be str, not bool\0"
    "copy() argument 1 must be str, not Null\0"
    "copy\0"
    "destino\0"
    "decode() argument 'encoding' must be str, not int\0"
    "decode() argument 'encoding' must be str, not flo\0"
    "decode() argument 'encoding' must be str, not list\0"
    "decode() argument 'encoding' must be str, not tup\0"
    "decode() argument 'encoding' must be str, not dict\0"
    "decode() argument 'encoding' must be str, not byte\0"
    "decode() argument 'encoding' must be str, not bool\0"
    "decode\0"
    "encoding=\"utf-8\",errors=\"strict\"\0"
    "ext\0"
    "move() argument 1 must be str, not int\0"
    "move() argument 1 must be str, not flo\0"
    "move() argument 1 must be str, not list\0"
    "move() argument 1 must be str, not tup\0"
    "move() argument 1 must be str, not dict\0"
    "move() argument 1 must be str, not byte\0"
    "move() argument 1 must be str, not bool\0"
    "move() argument 1 must be str, not Null\0"
    "move\0"
    "path\0"
    "read\0"
    "n=-1\0"
    "readline\0"
    "readlines\0"
    "save() argument 1 must be str, not int\0"
    "save() argument 1 must be str, not flo\0"
    "save() argument 1 must be str, not list\0"
    "save() argument 1 must be str, not tup\0"
    "save() argument 1 must be str, not dict\0"
    "save() argument 1 must be str, not byte\0"
    "save() argument 1 must be str, not bool\0"
    "save\0"
    "caminho=Null\0"
    "size\0"
    "write\0"
    "conteudo\0"
    "writelines() argument 1 must be list or tup, not int\0"
    "writelines() argument 1 must be list or tup, not flo\0"
    "writelines() argument 1 must be list or tup, not str\0"
    "writelines() argument 1 must be list or tup, not dict\0"
    "writelines() argument 1 must be list or tup, not byte\0"
    "writelines() argument 1 must be list or tup, not bool\0"
    "writelines() argument 1 must be list or tup, not Null\0"
    "writelines\0"
    "linhas\0"
    "PoolFileUpload\0"
    "content_type\0"
    "save() argument 1 must be str, not Null\0"
    "PoolQRCode\0"
    "add_data\0"
    "data\0"
    "clear\0"
    "make\0"
    "fit=Null\0"
    "make_image\0"
    "fill_color=Null,back_color=Null,name=Null\0"
    "Process\0"
    "kill\0"
    "sinal=15\0"
    "pid\0"
    "read() argument 1 must be int, not flo\0"
    "read() argument 1 must be int, not str\0"
    "read() argument 1 must be int, not list\0"
    "read() argument 1 must be int, not tup\0"
    "read() argument 1 must be int, not dict\0"
    "read() argument 1 must be int, not byte\0"
    "read() argument 1 must be int, not Null\0"
    "n=4096\0"
    "read_err() argument 1 must be int, not flo\0"
    "read_err() argument 1 must be int, not str\0"
    "read_err() argument 1 must be int, not list\0"
    "read_err() argument 1 must be int, not tup\0"
    "read_err() argument 1 must be int, not dict\0"
    "read_err() argument 1 must be int, not byte\0"
    "read_err() argument 1 must be int, not Null\0"
    "read_err\0"
    "resize\0"
    "colunas,linhas\0"
    "returncode\0"
    "wait\0"
    "write() argument 1 must be str, not int\0"
    "write() argument 1 must be str, not flo\0"
    "write() argument 1 must be str, not list\0"
    "write() argument 1 must be str, not tup\0"
    "write() argument 1 must be str, not dict\0"
    "write() argument 1 must be str, not byte\0"
    "write() argument 1 must be str, not bool\0"
    "write() argument 1 must be str, not Null\0"
    "texto\0"
    "QRImage\0"
    "width,height\0"
    "to_file\0"
    "QRPoolFile\0"
    "caminho\0"
    "cookie() argument 1 must be str, not int\0"
    "cookie() argument 1 must be str, not flo\0"
    "cookie() argument 1 must be str, not list\0"
    "cookie() argument 1 must be str, not tup\0"
    "cookie() argument 1 must be str, not dict\0"
    "cookie() argument 1 must be str, not byte\0"
    "cookie() argument 1 must be str, not bool\0"
    "cookie() argument 1 must be str, not Null\0"
    "RequestProxy\0"
    "nome\0"
    "file() argument 1 must be str, not int\0"
    "file() argument 1 must be str, not flo\0"
    "file() argument 1 must be str, not list\0"
    "file() argument 1 must be str, not tup\0"
    "file() argument 1 must be str, not dict\0"
    "file() argument 1 must be str, not byte\0"
    "file() argument 1 must be str, not bool\0"
    "file() argument 1 must be str, not Null\0"
    "file\0"
    "field,allowed=Null\0"
    "files() argument 1 must be str, not int\0"
    "files() argument 1 must be str, not flo\0"
    "files() argument 1 must be str, not list\0"
    "files() argument 1 must be str, not tup\0"
    "files() argument 1 must be str, not dict\0"
    "files() argument 1 must be str, not byte\0"
    "files() argument 1 must be str, not bool\0"
    "files() argument 1 must be str, not Null\0"
    "files\0"
    "key\0"
    "get_json\0"
    "header() argument 1 must be str, not int\0"
    "header() argument 1 must be str, not flo\0"
    "header() argument 1 must be str, not list\0"
    "header() argument 1 must be str, not tup\0"
    "header() argument 1 must be str, not dict\0"
    "header() argument 1 must be str, not byte\0"
    "header() argument 1 must be str, not bool\0"
    "header() argument 1 must be str, not Null\0"
    "'dict' object is not callable\0"
    "headers\0"
    "'Null' object is not callable\0"
    "method\0"
    "path_param() argument 1 must be str, not int\0"
    "path_param() argument 1 must be str, not flo\0"
    "path_param() argument 1 must be str, not list\0"
    "path_param() argument 1 must be str, not tup\0"
    "path_param() argument 1 must be str, not dict\0"
    "path_param() argument 1 must be str, not byte\0"
    "path_param() argument 1 must be str, not bool\0"
    "path_param() argument 1 must be str, not Null\0"
    "path_param\0"
    "query() argument 1 must be str, not int\0"
    "query() argument 1 must be str, not flo\0"
    "query() argument 1 must be str, not list\0"
    "query() argument 1 must be str, not tup\0"
    "query() argument 1 must be str, not dict\0"
    "query() argument 1 must be str, not byte\0"
    "query() argument 1 must be str, not bool\0"
    "query() argument 1 must be str, not Null\0"
    "query\0"
    "key=Null\0"
    "text\0"
    "'byte' object is not callable\0"
    "Response\0"
    "content\0"
    "content_type() argument 1 must be str, not int\0"
    "content_type() argument 1 must be str, not flo\0"
    "content_type() argument 1 must be str, not list\0"
    "content_type() argument 1 must be str, not tup\0"
    "content_type() argument 1 must be str, not dict\0"
    "content_type() argument 1 must be str, not byte\0"
    "content_type() argument 1 must be str, not bool\0"
    "content_type() argument 1 must be str, not Null\0"
    "esperado\0"
    "encoding=Null\0"
    "filename\0"
    "chave\0"
    "chave=Null\0"
    "'bool' object is not callable\0"
    "ok\0"
    "url\0"
    "RouteRegistrar\0"
    "register\0"
    "handler\0"
    "WsConnection\0"
    "on_message\0"
    "callback\0"
    "bad operand type for abs(): 'str'\0"
    "bad operand type for abs(): 'list'\0"
    "bad operand type for abs(): 'tup'\0"
    "bad operand type for abs(): 'dict'\0"
    "bad operand type for abs(): 'byte'\0"
    "bad operand type for abs(): 'Null'\0"
    "builtins\0"
    "abs\0"
    "addEnd\0"
    "addStart\0"
    "assert\0"
    "cond,esperado=Null,mensagem=Null\0"
    "bin\0"
    "bool\0"
    "chr\0"
    "'int' object is not iterable\0"
    "'flo' object is not iterable\0"
    "'bool' object is not iterable\0"
    "'Null' object is not iterable\0"
    "dict\0"
    "enumerate\0"
    "filter\0"
    "flo() argument must be a string or a real number, not 'list'\0"
    "flo() argument must be a string or a real number, not 'tup'\0"
    "flo() argument must be a string or a real number, not 'dict'\0"
    "flo() argument must be a string or a real number, not 'Null'\0"
    "flo\0"
    "gather\0"
    "hex\0"
    "input\0"
    "int() argument must be a string, a byte-like object or a real number, not 'list'\0"
    "int() argument must be a string, a byte-like object or a real number, not 'tup'\0"
    "int() argument must be a string, a byte-like object or a real number, not 'dict'\0"
    "int() argument must be a string, a byte-like object or a real number, not 'Null'\0"
    "int\0"
    "object of type 'int' has no len()\0"
    "object of type 'flo' has no len()\0"
    "object of type 'bool' has no len()\0"
    "len\0"
    "list\0"
    "load() argument 1 must be str, not int\0"
    "load() argument 1 must be str, not flo\0"
    "load() argument 1 must be str, not list\0"
    "load() argument 1 must be str, not tup\0"
    "load() argument 1 must be str, not dict\0"
    "load() argument 1 must be str, not byte\0"
    "load() argument 1 must be str, not bool\0"
    "load\0"
    "long\0"
    "map\0"
    "max\0"
    "min\0"
    "oct\0"
    "open() argument 1 must be str, not int\0"
    "open() argument 1 must be str, not flo\0"
    "open() argument 1 must be str, not list\0"
    "open() argument 1 must be str, not tup\0"
    "open() argument 1 must be str, not dict\0"
    "open() argument 1 must be str, not byte\0"
    "open() argument 1 must be str, not bool\0"
    "open() argument 1 must be str, not Null\0"
    "open\0"
    "path,mode=Null,encoding=Null\0"
    "ord() expected string of length 1, but int found\0"
    "ord() expected string of length 1, but flo found\0"
    "ord() expected string of length 1, but list found\0"
    "ord() expected string of length 1, but tup found\0"
    "ord() expected string of length 1, but dict found\0"
    "ord() expected string of length 1, but byte found\0"
    "ord() expected string of length 1, but bool found\0"
    "ord() expected string of length 1, but Null found\0"
    "ord\0"
    "pow\0"
    "base,expo,mod=Null\0"
    "range\0"
    "removeEnd() argument 1 must be list, not int\0"
    "removeEnd() argument 1 must be list, not flo\0"
    "removeEnd() argument 1 must be list, not str\0"
    "removeEnd() argument 1 must be list, not tup\0"
    "removeEnd() argument 1 must be list, not dict\0"
    "removeEnd() argument 1 must be list, not byte\0"
    "removeEnd() argument 1 must be list, not bool\0"
    "removeEnd() argument 1 must be list, not Null\0"
    "removeEnd\0"
    "removeStart() argument 1 must be list, not int\0"
    "removeStart() argument 1 must be list, not flo\0"
    "removeStart() argument 1 must be list, not str\0"
    "removeStart() argument 1 must be list, not tup\0"
    "removeStart() argument 1 must be list, not dict\0"
    "removeStart() argument 1 must be list, not byte\0"
    "removeStart() argument 1 must be list, not bool\0"
    "removeStart() argument 1 must be list, not Null\0"
    "removeStart\0"
    "'int' object is not reversible\0"
    "'flo' object is not reversible\0"
    "'bool' object is not reversible\0"
    "'Null' object is not reversible\0"
    "reversed\0"
    "type str doesn't define __round__ method\0"
    "type list doesn't define __round__ method\0"
    "type tup doesn't define __round__ method\0"
    "type dict doesn't define __round__ method\0"
    "type byte doesn't define __round__ method\0"
    "type Null doesn't define __round__ method\0"
    "round\0"
    "sleep() argument must be int or flo, not str\0"
    "sleep() argument must be int or flo, not list\0"
    "sleep() argument must be int or flo, not tup\0"
    "sleep() argument must be int or flo, not dict\0"
    "sleep() argument must be int or flo, not byte\0"
    "sleep() argument must be int or flo, not Null\0"
    "sleep\0"
    "sorted\0"
    "str\0"
    "sum() argument 1 must be list or tup, not int\0"
    "sum() argument 1 must be list or tup, not flo\0"
    "sum() argument 1 must be list or tup, not str\0"
    "sum() argument 1 must be list or tup, not dict\0"
    "sum() argument 1 must be list or tup, not byte\0"
    "sum() argument 1 must be list or tup, not bool\0"
    "sum() argument 1 must be list or tup, not Null\0"
    "sum\0"
    "tup\0"
    "type\0"
    "zip\0"
    "byte\0"
    "capitalize\0"
    "center\0"
    "width,fillbyte=Null\0"
    "argument should be integer or byte-like object, not 'flo'\0"
    "argument should be integer or byte-like object, not 'str'\0"
    "argument should be integer or byte-like object, not 'list'\0"
    "argument should be integer or byte-like object, not 'tup'\0"
    "argument should be integer or byte-like object, not 'dict'\0"
    "argument should be integer or byte-like object, not 'Null'\0"
    "contains\0"
    "count\0"
    "sub,inicio=0,fim=Null\0"
    "endswith first arg must be byte or a tuple of byte, not int\0"
    "endswith first arg must be byte or a tuple of byte, not flo\0"
    "endswith first arg must be byte or a tuple of byte, not str\0"
    "endswith first arg must be byte or a tuple of byte, not dict\0"
    "endswith first arg must be byte or a tuple of byte, not bool\0"
    "endswith first arg must be byte or a tuple of byte, not Null\0"
    "endswith\0"
    "sufixo,inicio=0,fim=Null\0"
    "expandtabs\0"
    "tabsize=8\0"
    "find\0"
    "has\0"
    "sep must be str or bytes, not int\0"
    "sep must be str or bytes, not flo\0"
    "sep must be str or bytes, not list\0"
    "sep must be str or bytes, not tup\0"
    "sep must be str or bytes, not dict\0"
    "sep must be str or bytes, not bool\0"
    "sep=Null,bytes_per_sep=1\0"
    "index\0"
    "isalnum\0"
    "isalpha\0"
    "isascii\0"
    "isdigit\0"
    "islower\0"
    "isspace\0"
    "istitle\0"
    "isupper\0"
    "join() argument 1 must be list, tup, str or bytes, not int\0"
    "join() argument 1 must be list, tup, str or bytes, not flo\0"
    "join() argument 1 must be list, tup, str or bytes, not dict\0"
    "join() argument 1 must be list, tup, str or bytes, not bool\0"
    "join() argument 1 must be list, tup, str or bytes, not Null\0"
    "join\0"
    "lista\0"
    "ljust\0"
    "lower\0"
    "a byte-like object is required, not 'int'\0"
    "a byte-like object is required, not 'flo'\0"
    "a byte-like object is required, not 'str'\0"
    "a byte-like object is required, not 'list'\0"
    "a byte-like object is required, not 'tup'\0"
    "a byte-like object is required, not 'dict'\0"
    "a byte-like object is required, not 'bool'\0"
    "lstrip\0"
    "chars=Null\0"
    "maketrans\0"
    "de,para\0"
    "a byte-like object is required, not 'Null'\0"
    "partition\0"
    "sep\0"
    "removeprefix\0"
    "p\0"
    "removesuffix\0"
    "replace\0"
    "old,new,count=-1\0"
    "rfind\0"
    "rindex\0"
    "rjust\0"
    "rpartition\0"
    "rsplit\0"
    "sep=Null,maxsplit=-1\0"
    "rstrip\0"
    "splitlines\0"
    "keepends=False\0"
    "startswith first arg must be byte or a tuple of byte, not int\0"
    "startswith first arg must be byte or a tuple of byte, not flo\0"
    "startswith first arg must be byte or a tuple of byte, not str\0"
    "startswith first arg must be byte or a tuple of byte, not dict\0"
    "startswith first arg must be byte or a tuple of byte, not bool\0"
    "startswith first arg must be byte or a tuple of byte, not Null\0"
    "startswith\0"
    "prefixo,inicio=0,fim=Null\0"
    "strip\0"
    "swapcase\0"
    "title\0"
    "translate\0"
    "tabela,delete=Null\0"
    "upper\0"
    "zfill\0"
    "largura\0"
    "base64() argument 1 must be byte, not int\0"
    "base64() argument 1 must be byte, not flo\0"
    "base64() argument 1 must be byte, not str\0"
    "base64() argument 1 must be byte, not list\0"
    "base64() argument 1 must be byte, not tup\0"
    "base64() argument 1 must be byte, not dict\0"
    "base64() argument 1 must be byte, not bool\0"
    "base64() argument 1 must be byte, not Null\0"
    "base64\0"
    "b\0"
    "concat() argument 1 must be list or tup, not int\0"
    "concat() argument 1 must be list or tup, not flo\0"
    "concat() argument 1 must be list or tup, not str\0"
    "concat() argument 1 must be list or tup, not dict\0"
    "concat() argument 1 must be list or tup, not byte\0"
    "concat() argument 1 must be list or tup, not bool\0"
    "concat() argument 1 must be list or tup, not Null\0"
    "concat\0"
    "frombase64() argument 1 must be str, not int\0"
    "frombase64() argument 1 must be str, not flo\0"
    "frombase64() argument 1 must be str, not list\0"
    "frombase64() argument 1 must be str, not tup\0"
    "frombase64() argument 1 must be str, not dict\0"
    "frombase64() argument 1 must be str, not byte\0"
    "frombase64() argument 1 must be str, not bool\0"
    "frombase64() argument 1 must be str, not Null\0"
    "frombase64\0"
    "s\0"
    "fromhex() argument must be str, not int\0"
    "fromhex() argument must be str, not flo\0"
    "fromhex() argument must be str, not list\0"
    "fromhex() argument must be str, not tup\0"
    "fromhex() argument must be str, not dict\0"
    "fromhex() argument must be str, not byte\0"
    "fromhex() argument must be str, not bool\0"
    "fromhex() argument must be str, not Null\0"
    "fromhex\0"
    "fromint\0"
    "n,length=Null,byteorder=Null\0"
    "b,i\0"
    "hex() argument 1 must be byte, not int\0"
    "hex() argument 1 must be byte, not flo\0"
    "hex() argument 1 must be byte, not str\0"
    "hex() argument 1 must be byte, not list\0"
    "hex() argument 1 must be byte, not tup\0"
    "hex() argument 1 must be byte, not dict\0"
    "hex() argument 1 must be byte, not bool\0"
    "hex() argument 1 must be byte, not Null\0"
    "cannot convert 'flo' object to bytes\0"
    "cannot convert 'dict' object to bytes\0"
    "cannot convert 'bool' object to bytes\0"
    "cannot convert 'Null' object to bytes\0"
    "new\0"
    "x=Null\0"
    "slice() argument 1 must be byte, not int\0"
    "slice() argument 1 must be byte, not flo\0"
    "slice() argument 1 must be byte, not str\0"
    "slice() argument 1 must be byte, not list\0"
    "slice() argument 1 must be byte, not tup\0"
    "slice() argument 1 must be byte, not dict\0"
    "slice() argument 1 must be byte, not bool\0"
    "slice() argument 1 must be byte, not Null\0"
    "slice\0"
    "b,ini=Null,fim=Null\0"
    "toint() argument 1 must be byte, not int\0"
    "toint() argument 1 must be byte, not flo\0"
    "toint() argument 1 must be byte, not str\0"
    "toint() argument 1 must be byte, not list\0"
    "toint() argument 1 must be byte, not tup\0"
    "toint() argument 1 must be byte, not dict\0"
    "toint() argument 1 must be byte, not bool\0"
    "toint() argument 1 must be byte, not Null\0"
    "toint\0"
    "b,byteorder=Null\0"
    "tolist() argument 1 must be byte, not int\0"
    "tolist() argument 1 must be byte, not flo\0"
    "tolist() argument 1 must be byte, not str\0"
    "tolist() argument 1 must be byte, not list\0"
    "tolist() argument 1 must be byte, not tup\0"
    "tolist() argument 1 must be byte, not dict\0"
    "tolist() argument 1 must be byte, not bool\0"
    "tolist() argument 1 must be byte, not Null\0"
    "tolist\0"
    "xor\0"
    "dados,chave\0"
    "asdict() argument 1 must be Entity, not int\0"
    "asdict() argument 1 must be Entity, not flo\0"
    "asdict() argument 1 must be Entity, not str\0"
    "asdict() argument 1 must be Entity, not list\0"
    "asdict() argument 1 must be Entity, not tup\0"
    "asdict() argument 1 must be Entity, not dict\0"
    "asdict() argument 1 must be Entity, not byte\0"
    "asdict() argument 1 must be Entity, not bool\0"
    "asdict() argument 1 must be Entity, not Null\0"
    "datasentity\0"
    "asdict\0"
    "asjson() argument 1 must be Entity, not int\0"
    "asjson() argument 1 must be Entity, not flo\0"
    "asjson() argument 1 must be Entity, not str\0"
    "asjson() argument 1 must be Entity, not list\0"
    "asjson() argument 1 must be Entity, not tup\0"
    "asjson() argument 1 must be Entity, not dict\0"
    "asjson() argument 1 must be Entity, not byte\0"
    "asjson() argument 1 must be Entity, not bool\0"
    "asjson() argument 1 must be Entity, not Null\0"
    "asjson\0"
    "aslist() argument 1 must be Entity, not int\0"
    "aslist() argument 1 must be Entity, not flo\0"
    "aslist() argument 1 must be Entity, not str\0"
    "aslist() argument 1 must be Entity, not list\0"
    "aslist() argument 1 must be Entity, not tup\0"
    "aslist() argument 1 must be Entity, not dict\0"
    "aslist() argument 1 must be Entity, not byte\0"
    "aslist() argument 1 must be Entity, not bool\0"
    "aslist() argument 1 must be Entity, not Null\0"
    "aslist\0"
    "astuple() argument 1 must be Entity, not int\0"
    "astuple() argument 1 must be Entity, not flo\0"
    "astuple() argument 1 must be Entity, not str\0"
    "astuple() argument 1 must be Entity, not list\0"
    "astuple() argument 1 must be Entity, not tup\0"
    "astuple() argument 1 must be Entity, not dict\0"
    "astuple() argument 1 must be Entity, not byte\0"
    "astuple() argument 1 must be Entity, not bool\0"
    "astuple() argument 1 must be Entity, not Null\0"
    "astuple\0"
    "dataentity\0"
    "date\0"
    "datahora\0"
    "hora\0"
    "hours=Null,minutes=Null,days=Null\0"
    "monotonic\0"
    "now\0"
    "time\0"
    "timestamp\0"
    "timestamp_ms\0"
    "today\0"
    "chave,default=Null\0"
    "items\0"
    "keys\0"
    "pop\0"
    "update() argument 1 must be dict, not int\0"
    "update() argument 1 must be dict, not flo\0"
    "update() argument 1 must be dict, not str\0"
    "update() argument 1 must be dict, not list\0"
    "update() argument 1 must be dict, not tup\0"
    "update() argument 1 must be dict, not byte\0"
    "update() argument 1 must be dict, not bool\0"
    "update() argument 1 must be dict, not Null\0"
    "update\0"
    "outro\0"
    "value\0"
    "values\0"
    "dotenv\0"
    "path=Null\0"
    "b64decode() argument 1 must be str, not int\0"
    "b64decode() argument 1 must be str, not flo\0"
    "b64decode() argument 1 must be str, not list\0"
    "b64decode() argument 1 must be str, not tup\0"
    "b64decode() argument 1 must be str, not dict\0"
    "b64decode() argument 1 must be str, not byte\0"
    "b64decode() argument 1 must be str, not bool\0"
    "b64decode() argument 1 must be str, not Null\0"
    "hash\0"
    "b64decode\0"
    "b64encode\0"
    "dado\0"
    "check\0"
    "senha_hash,senha_digitada\0"
    "crypt\0"
    "senha\0"
    "sha256\0"
    "jinker\0"
    "name=Null,oauth=Null,static_folder=Null,static_url=Null,route_prefix=Null,servidor=Null\0"
    "JinkerRequest\0"
    "cors() argument 1 must be Jinker, not int\0"
    "cors() argument 1 must be Jinker, not flo\0"
    "cors() argument 1 must be Jinker, not str\0"
    "cors() argument 1 must be Jinker, not list\0"
    "cors() argument 1 must be Jinker, not tup\0"
    "cors() argument 1 must be Jinker, not dict\0"
    "cors() argument 1 must be Jinker, not byte\0"
    "cors() argument 1 must be Jinker, not bool\0"
    "cors() argument 1 must be Jinker, not Null\0"
    "cors\0"
    "*apps,options=Null,origins=Null,permiser=Null,local=True\0"
    "jsonify\0"
    "render() argument 1 must be str, not int\0"
    "render() argument 1 must be str, not flo\0"
    "render() argument 1 must be str, not list\0"
    "render() argument 1 must be str, not tup\0"
    "render() argument 1 must be str, not dict\0"
    "render() argument 1 must be str, not byte\0"
    "render() argument 1 must be str, not bool\0"
    "render() argument 1 must be str, not Null\0"
    "render\0"
    "folder_or_file,file=Null\0"
    "request\0"
    "parse() argument 1 must be str, not int\0"
    "parse() argument 1 must be str, not flo\0"
    "parse() argument 1 must be str, not byte\0"
    "parse() argument 1 must be str, not bool\0"
    "parse() argument 1 must be str, not Null\0"
    "parse\0"
    "stringify\0"
    "jwt\0"
    "token,secret\0"
    "gen\0"
    "payload,secret,algorithm=Null\0"
    "append\0"
    "item\0"
    "extend() argument 1 must be list or tup, not int\0"
    "extend() argument 1 must be list or tup, not flo\0"
    "extend() argument 1 must be list or tup, not str\0"
    "extend() argument 1 must be list or tup, not dict\0"
    "extend() argument 1 must be list or tup, not byte\0"
    "extend() argument 1 must be list or tup, not bool\0"
    "extend() argument 1 must be list or tup, not Null\0"
    "extend\0"
    "outra\0"
    "item,inicio=0,fim=len\0"
    "insert\0"
    "i,item\0"
    "i=-1\0"
    "remove\0"
    "reverse\0"
    "sort\0"
    "mail\0"
    "os\0"
    "chdir() argument 1 must be str, not int\0"
    "chdir() argument 1 must be str, not flo\0"
    "chdir() argument 1 must be str, not list\0"
    "chdir() argument 1 must be str, not tup\0"
    "chdir() argument 1 must be str, not dict\0"
    "chdir() argument 1 must be str, not byte\0"
    "chdir() argument 1 must be str, not bool\0"
    "chdir() argument 1 must be str, not Null\0"
    "chdir\0"
    "cmd() argument 1 must be str, not int\0"
    "cmd() argument 1 must be str, not flo\0"
    "cmd() argument 1 must be str, not list\0"
    "cmd() argument 1 must be str, not tup\0"
    "cmd() argument 1 must be str, not dict\0"
    "cmd() argument 1 must be str, not byte\0"
    "cmd() argument 1 must be str, not bool\0"
    "cmd() argument 1 must be str, not Null\0"
    "cmd\0"
    "command,capture=False\0"
    "src,dst\0"
    "cwd\0"
    "environ() argument 1 must be str, not int\0"
    "environ() argument 1 must be str, not flo\0"
    "environ() argument 1 must be str, not list\0"
    "environ() argument 1 must be str, not tup\0"
    "environ() argument 1 must be str, not dict\0"
    "environ() argument 1 must be str, not byte\0"
    "environ() argument 1 must be str, not bool\0"
    "environ\0"
    "exists() argument 1 must be str, not int\0"
    "exists() argument 1 must be str, not flo\0"
    "exists() argument 1 must be str, not list\0"
    "exists() argument 1 must be str, not tup\0"
    "exists() argument 1 must be str, not dict\0"
    "exists() argument 1 must be str, not byte\0"
    "exists() argument 1 must be str, not bool\0"
    "exists() argument 1 must be str, not Null\0"
    "exists\0"
    "getenv() argument 1 must be str, not int\0"
    "getenv() argument 1 must be str, not flo\0"
    "getenv() argument 1 must be str, not list\0"
    "getenv() argument 1 must be str, not tup\0"
    "getenv() argument 1 must be str, not dict\0"
    "getenv() argument 1 must be str, not byte\0"
    "getenv() argument 1 must be str, not bool\0"
    "getenv() argument 1 must be str, not Null\0"
    "getenv\0"
    "key,default=Null\0"
    "glob() argument 1 must be str, not int\0"
    "glob() argument 1 must be str, not flo\0"
    "glob() argument 1 must be str, not list\0"
    "glob() argument 1 must be str, not tup\0"
    "glob() argument 1 must be str, not dict\0"
    "glob() argument 1 must be str, not byte\0"
    "glob() argument 1 must be str, not bool\0"
    "glob() argument 1 must be str, not Null\0"
    "glob\0"
    "ipmach\0"
    "isdir() argument 1 must be str, not int\0"
    "isdir() argument 1 must be str, not flo\0"
    "isdir() argument 1 must be str, not list\0"
    "isdir() argument 1 must be str, not tup\0"
    "isdir() argument 1 must be str, not dict\0"
    "isdir() argument 1 must be str, not byte\0"
    "isdir() argument 1 must be str, not bool\0"
    "isdir() argument 1 must be str, not Null\0"
    "isdir\0"
    "isfile() argument 1 must be str, not int\0"
    "isfile() argument 1 must be str, not flo\0"
    "isfile() argument 1 must be str, not list\0"
    "isfile() argument 1 must be str, not tup\0"
    "isfile() argument 1 must be str, not dict\0"
    "isfile() argument 1 must be str, not byte\0"
    "isfile() argument 1 must be str, not bool\0"
    "isfile() argument 1 must be str, not Null\0"
    "isfile\0"
    "loadFile() argument 1 must be str, not int\0"
    "loadFile() argument 1 must be str, not flo\0"
    "loadFile() argument 1 must be str, not list\0"
    "loadFile() argument 1 must be str, not tup\0"
    "loadFile() argument 1 must be str, not dict\0"
    "loadFile() argument 1 must be str, not byte\0"
    "loadFile() argument 1 must be str, not bool\0"
    "loadFile() argument 1 must be str, not Null\0"
    "loadFile\0"
    "path,mode=Null\0"
    "ls() argument 1 must be str, not int\0"
    "ls() argument 1 must be str, not flo\0"
    "ls() argument 1 must be str, not list\0"
    "ls() argument 1 must be str, not tup\0"
    "ls() argument 1 must be str, not dict\0"
    "ls() argument 1 must be str, not byte\0"
    "ls() argument 1 must be str, not bool\0"
    "ls() argument 1 must be str, not Null\0"
    "ls\0"
    "mkdir() argument 1 must be str, not int\0"
    "mkdir() argument 1 must be str, not flo\0"
    "mkdir() argument 1 must be str, not list\0"
    "mkdir() argument 1 must be str, not tup\0"
    "mkdir() argument 1 must be str, not dict\0"
    "mkdir() argument 1 must be str, not byte\0"
    "mkdir() argument 1 must be str, not bool\0"
    "mkdir() argument 1 must be str, not Null\0"
    "mkdir\0"
    "path,exist_ok=Null\0"
    "pathFile() argument 1 must be str, not int\0"
    "pathFile() argument 1 must be str, not flo\0"
    "pathFile() argument 1 must be str, not list\0"
    "pathFile() argument 1 must be str, not tup\0"
    "pathFile() argument 1 must be str, not dict\0"
    "pathFile() argument 1 must be str, not byte\0"
    "pathFile() argument 1 must be str, not bool\0"
    "pathFile() argument 1 must be str, not Null\0"
    "pathFile\0"
    "pathFolder() argument 1 must be str, not int\0"
    "pathFolder() argument 1 must be str, not flo\0"
    "pathFolder() argument 1 must be str, not list\0"
    "pathFolder() argument 1 must be str, not tup\0"
    "pathFolder() argument 1 must be str, not dict\0"
    "pathFolder() argument 1 must be str, not byte\0"
    "pathFolder() argument 1 must be str, not bool\0"
    "pathFolder() argument 1 must be str, not Null\0"
    "pathFolder\0"
    "readFile() argument 1 must be str, not int\0"
    "readFile() argument 1 must be str, not flo\0"
    "readFile() argument 1 must be str, not list\0"
    "readFile() argument 1 must be str, not tup\0"
    "readFile() argument 1 must be str, not dict\0"
    "readFile() argument 1 must be str, not byte\0"
    "readFile() argument 1 must be str, not bool\0"
    "readFile() argument 1 must be str, not Null\0"
    "readFile\0"
    "path,encoding=Null\0"
    "rename\0"
    "rmdir() argument 1 must be str, not int\0"
    "rmdir() argument 1 must be str, not flo\0"
    "rmdir() argument 1 must be str, not list\0"
    "rmdir() argument 1 must be str, not tup\0"
    "rmdir() argument 1 must be str, not dict\0"
    "rmdir() argument 1 must be str, not byte\0"
    "rmdir() argument 1 must be str, not bool\0"
    "rmdir() argument 1 must be str, not Null\0"
    "rmdir\0"
    "path,force=Null\0"
    "run() argument 1 must be list or str, not int\0"
    "run() argument 1 must be list or str, not flo\0"
    "run() argument 1 must be list or str, not dict\0"
    "run() argument 1 must be list or str, not byte\0"
    "run() argument 1 must be list or str, not bool\0"
    "run() argument 1 must be list or str, not Null\0"
    "run\0"
    "args,capture=False,pty=False\0"
    "size() argument 1 must be str, not int\0"
    "size() argument 1 must be str, not flo\0"
    "size() argument 1 must be str, not list\0"
    "size() argument 1 must be str, not tup\0"
    "size() argument 1 must be str, not dict\0"
    "size() argument 1 must be str, not byte\0"
    "size() argument 1 must be str, not bool\0"
    "size() argument 1 must be str, not Null\0"
    "warn\0"
    "text=Null,color=Null\0"
    "writeFile\0"
    "path,content,encoding=Null\0"
    "psodbc\0"
    "connect\0"
    "driver=Null,host=Null,port=Null,user=Null,password=Null,database=Null,base=Null,url=Null\0"
    "base=Null,cmd=Null,table=Null\0"
    "qrcode\0"
    "ERROR_CORRECT_H\0"
    "ERROR_CORRECT_L\0"
    "ERROR_CORRECT_M\0"
    "ERROR_CORRECT_Q\0"
    "QRCode\0"
    "version=Null,error_correction=Null,box_size=Null,border=Null\0"
    "data,save=Null,size=Null,border=Null,color=Null,bg=Null,name=Null,error_correction=Null,qr32=Null\0"
    "data,error_correction=Null,box_size=Null,border=Null,fill_color=Null,back_color=Null,name=Null\0"
    "compile() argument 1 must be str, not int\0"
    "compile() argument 1 must be str, not flo\0"
    "compile() argument 1 must be str, not list\0"
    "compile() argument 1 must be str, not tup\0"
    "compile() argument 1 must be str, not dict\0"
    "compile() argument 1 must be str, not byte\0"
    "compile() argument 1 must be str, not bool\0"
    "compile() argument 1 must be str, not Null\0"
    "regex\0"
    "compile\0"
    "escape() argument 1 must be str, not int\0"
    "escape() argument 1 must be str, not flo\0"
    "escape() argument 1 must be str, not list\0"
    "escape() argument 1 must be str, not tup\0"
    "escape() argument 1 must be str, not dict\0"
    "escape() argument 1 must be str, not byte\0"
    "escape() argument 1 must be str, not bool\0"
    "escape() argument 1 must be str, not Null\0"
    "escape\0"
    "pattern,string\0"
    "pattern,string,maxsplit=Null\0"
    "pattern,repl,string,count=Null\0"
    "url,headers=Null,body=Null,timeout=Null,stream=Null,max_size=Null,fields=Null,file=Null,save=Null\0"
    "head() argument 1 must be str, not int\0"
    "head() argument 1 must be str, not flo\0"
    "head() argument 1 must be str, not list\0"
    "head() argument 1 must be str, not tup\0"
    "head() argument 1 must be str, not dict\0"
    "head() argument 1 must be str, not byte\0"
    "head() argument 1 must be str, not bool\0"
    "head() argument 1 must be str, not Null\0"
    "head\0"
    "url,headers=Null,timeout=Null\0"
    "ws_connect() argument 1 must be str, not int\0"
    "ws_connect() argument 1 must be str, not flo\0"
    "ws_connect() argument 1 must be str, not list\0"
    "ws_connect() argument 1 must be str, not tup\0"
    "ws_connect() argument 1 must be str, not dict\0"
    "ws_connect() argument 1 must be str, not byte\0"
    "ws_connect() argument 1 must be str, not bool\0"
    "ws_connect() argument 1 must be str, not Null\0"
    "ws_connect\0"
    "socket\0"
    "accept\0"
    "bind(): AF_INET address must be tuple, not int\0"
    "bind(): AF_INET address must be tuple, not flo\0"
    "bind(): AF_INET address must be tuple, not str\0"
    "bind(): AF_INET address must be tuple, not dict\0"
    "bind(): AF_INET address must be tuple, not byte\0"
    "bind(): AF_INET address must be tuple, not bool\0"
    "bind(): AF_INET address must be tuple, not Null\0"
    "bind\0"
    "address\0"
    "connect(): AF_INET address must be tuple, not int\0"
    "connect(): AF_INET address must be tuple, not flo\0"
    "connect(): AF_INET address must be tuple, not str\0"
    "connect(): AF_INET address must be tuple, not dict\0"
    "connect(): AF_INET address must be tuple, not byte\0"
    "connect(): AF_INET address must be tuple, not bool\0"
    "connect(): AF_INET address must be tuple, not Null\0"
    "connect_ex(): AF_INET address must be tuple, not int\0"
    "connect_ex(): AF_INET address must be tuple, not flo\0"
    "connect_ex(): AF_INET address must be tuple, not str\0"
    "connect_ex(): AF_INET address must be tuple, not dict\0"
    "connect_ex(): AF_INET address must be tuple, not byte\0"
    "connect_ex(): AF_INET address must be tuple, not bool\0"
    "connect_ex(): AF_INET address must be tuple, not Null\0"
    "connect_ex\0"
    "detach\0"
    "dup\0"
    "family\0"
    "fileno\0"
    "getblocking\0"
    "getpeername\0"
    "getsockname\0"
    "getsockopt\0"
    "level,optname,buflen=Null\0"
    "gettimeout\0"
    "listen\0"
    "backlog=Null\0"
    "proto\0"
    "recv\0"
    "bufsize,flags=Null\0"
    "recvfrom\0"
    "data,flags=Null\0"
    "sendall\0"
    "sendto\0"
    "data,address,flags=Null\0"
    "setblocking\0"
    "flag\0"
    "setsockopt\0"
    "level,optname,value\0"
    "settimeout\0"
    "timeout\0"
    "shutdown\0"
    "how\0"
    "sockets\0"
    "AF_INET\0"
    "AF_INET6\0"
    "AF_PACKET\0"
    "AF_UNIX\0"
    "AF_UNSPEC\0"
    "AI_ADDRCONFIG\0"
    "AI_ALL\0"
    "AI_CANONNAME\0"
    "AI_NUMERICHOST\0"
    "AI_NUMERICSERV\0"
    "AI_PASSIVE\0"
    "AI_V4MAPPED\0"
    "INADDR_ANY\0"
    "INADDR_BROADCAST\0"
    "INADDR_LOOPBACK\0"
    "IPPROTO_ICMP\0"
    "IPPROTO_IP\0"
    "IPPROTO_RAW\0"
    "IPPROTO_TCP\0"
    "IPPROTO_UDP\0"
    "IPV6_V6ONLY\0"
    "IP_ADD_MEMBERSHIP\0"
    "IP_DROP_MEMBERSHIP\0"
    "IP_MULTICAST_LOOP\0"
    "IP_MULTICAST_TTL\0"
    "IP_TTL\0"
    "MSG_DONTROUTE\0"
    "MSG_DONTWAIT\0"
    "MSG_OOB\0"
    "MSG_PEEK\0"
    "MSG_TRUNC\0"
    "MSG_WAITALL\0"
    "NI_DGRAM\0"
    "NI_NAMEREQD\0"
    "NI_NOFQDN\0"
    "NI_NUMERICHOST\0"
    "NI_NUMERICSERV\0"
    "SHUT_RD\0"
    "SHUT_RDWR\0"
    "SHUT_WR\0"
    "SOCK_DGRAM\0"
    "SOCK_RAW\0"
    "SOCK_SEQPACKET\0"
    "SOCK_STREAM\0"
    "SOL_SOCKET\0"
    "SOMAXCONN\0"
    "SO_BROADCAST\0"
    "SO_DONTROUTE\0"
    "SO_ERROR\0"
    "SO_KEEPALIVE\0"
    "SO_LINGER\0"
    "SO_OOBINLINE\0"
    "SO_RCVBUF\0"
    "SO_RCVTIMEO\0"
    "SO_REUSEADDR\0"
    "SO_REUSEPORT\0"
    "SO_SNDBUF\0"
    "SO_SNDTIMEO\0"
    "SO_TYPE\0"
    "TCP_KEEPCNT\0"
    "TCP_KEEPIDLE\0"
    "TCP_KEEPINTVL\0"
    "TCP_NODELAY\0"
    "create_connection(): AF_INET address must be tuple, not int\0"
    "create_connection(): AF_INET address must be tuple, not flo\0"
    "create_connection(): AF_INET address must be tuple, not str\0"
    "create_connection(): AF_INET address must be tuple, not dict\0"
    "create_connection(): AF_INET address must be tuple, not byte\0"
    "create_connection(): AF_INET address must be tuple, not bool\0"
    "create_connection(): AF_INET address must be tuple, not Null\0"
    "create_connection\0"
    "address,timeout=Null,source_address=Null\0"
    "create_server(): AF_INET address must be tuple, not int\0"
    "create_server(): AF_INET address must be tuple, not flo\0"
    "create_server(): AF_INET address must be tuple, not str\0"
    "create_server(): AF_INET address must be tuple, not dict\0"
    "create_server(): AF_INET address must be tuple, not byte\0"
    "create_server(): AF_INET address must be tuple, not bool\0"
    "create_server(): AF_INET address must be tuple, not Null\0"
    "create_server\0"
    "address,backlog=Null,reuse_port=Null\0"
    "getaddrinfo\0"
    "host,port,family=Null,type=Null,proto=Null,flags=Null\0"
    "getdefaulttimeout\0"
    "getfqdn\0"
    "name=Null\0"
    "gethostbyaddr() argument 1 must be str, not int\0"
    "gethostbyaddr() argument 1 must be str, not flo\0"
    "gethostbyaddr() argument 1 must be str, not list\0"
    "gethostbyaddr() argument 1 must be str, not tup\0"
    "gethostbyaddr() argument 1 must be str, not dict\0"
    "gethostbyaddr() argument 1 must be str, not byte\0"
    "gethostbyaddr() argument 1 must be str, not bool\0"
    "gethostbyaddr() argument 1 must be str, not Null\0"
    "gethostbyaddr\0"
    "gethostbyname() argument 1 must be str, not int\0"
    "gethostbyname() argument 1 must be str, not flo\0"
    "gethostbyname() argument 1 must be str, not list\0"
    "gethostbyname() argument 1 must be str, not tup\0"
    "gethostbyname() argument 1 must be str, not dict\0"
    "gethostbyname() argument 1 must be str, not byte\0"
    "gethostbyname() argument 1 must be str, not bool\0"
    "gethostbyname() argument 1 must be str, not Null\0"
    "gethostbyname\0"
    "hostname\0"
    "gethostbyname_ex() argument 1 must be str, not int\0"
    "gethostbyname_ex() argument 1 must be str, not flo\0"
    "gethostbyname_ex() argument 1 must be str, not list\0"
    "gethostbyname_ex() argument 1 must be str, not tup\0"
    "gethostbyname_ex() argument 1 must be str, not dict\0"
    "gethostbyname_ex() argument 1 must be str, not byte\0"
    "gethostbyname_ex() argument 1 must be str, not bool\0"
    "gethostbyname_ex() argument 1 must be str, not Null\0"
    "gethostbyname_ex\0"
    "gethostname\0"
    "getnameinfo\0"
    "sockaddr,flags=Null\0"
    "getprotobyname() argument 1 must be str, not int\0"
    "getprotobyname() argument 1 must be str, not flo\0"
    "getprotobyname() argument 1 must be str, not list\0"
    "getprotobyname() argument 1 must be str, not tup\0"
    "getprotobyname() argument 1 must be str, not dict\0"
    "getprotobyname() argument 1 must be str, not byte\0"
    "getprotobyname() argument 1 must be str, not bool\0"
    "getprotobyname() argument 1 must be str, not Null\0"
    "getprotobyname\0"
    "protocolname\0"
    "getservbyname() argument 1 must be str, not int\0"
    "getservbyname() argument 1 must be str, not flo\0"
    "getservbyname() argument 1 must be str, not list\0"
    "getservbyname() argument 1 must be str, not tup\0"
    "getservbyname() argument 1 must be str, not dict\0"
    "getservbyname() argument 1 must be str, not byte\0"
    "getservbyname() argument 1 must be str, not bool\0"
    "getservbyname() argument 1 must be str, not Null\0"
    "getservbyname\0"
    "servicename,protocolname=Null\0"
    "getservbyport\0"
    "port,protocolname=Null\0"
    "has_dualstack_ipv6\0"
    "htonl\0"
    "x\0"
    "htons\0"
    "if_indextoname\0"
    "if_index\0"
    "if_nameindex\0"
    "if_nametoindex() argument 1 must be str, not int\0"
    "if_nametoindex() argument 1 must be str, not flo\0"
    "if_nametoindex() argument 1 must be str, not list\0"
    "if_nametoindex() argument 1 must be str, not tup\0"
    "if_nametoindex() argument 1 must be str, not dict\0"
    "if_nametoindex() argument 1 must be str, not byte\0"
    "if_nametoindex() argument 1 must be str, not bool\0"
    "if_nametoindex() argument 1 must be str, not Null\0"
    "if_nametoindex\0"
    "if_name\0"
    "inet_aton() argument 1 must be str, not int\0"
    "inet_aton() argument 1 must be str, not flo\0"
    "inet_aton() argument 1 must be str, not list\0"
    "inet_aton() argument 1 must be str, not tup\0"
    "inet_aton() argument 1 must be str, not dict\0"
    "inet_aton() argument 1 must be str, not byte\0"
    "inet_aton() argument 1 must be str, not bool\0"
    "inet_aton() argument 1 must be str, not Null\0"
    "inet_aton\0"
    "ip_string\0"
    "inet_ntoa\0"
    "packed_ip\0"
    "inet_ntop\0"
    "address_family,packed_ip\0"
    "inet_pton\0"
    "address_family,ip_string\0"
    "ntohl\0"
    "ntohs\0"
    "setdefaulttimeout\0"
    "family=Null,type=Null,proto=Null\0"
    "socketpair\0"
    "connect() argument 1 must be str, not int\0"
    "connect() argument 1 must be str, not flo\0"
    "connect() argument 1 must be str, not list\0"
    "connect() argument 1 must be str, not tup\0"
    "connect() argument 1 must be str, not dict\0"
    "connect() argument 1 must be str, not byte\0"
    "connect() argument 1 must be str, not bool\0"
    "connect() argument 1 must be str, not Null\0"
    "sqlite3\0"
    "database\0"
    "casefold\0"
    "width,fillchar=Null\0"
    "contains() argument 1 must be str, not int\0"
    "contains() argument 1 must be str, not flo\0"
    "contains() argument 1 must be str, not list\0"
    "contains() argument 1 must be str, not tup\0"
    "contains() argument 1 must be str, not dict\0"
    "contains() argument 1 must be str, not byte\0"
    "contains() argument 1 must be str, not bool\0"
    "contains() argument 1 must be str, not Null\0"
    "count() argument 1 must be str, not int\0"
    "count() argument 1 must be str, not flo\0"
    "count() argument 1 must be str, not list\0"
    "count() argument 1 must be str, not tup\0"
    "count() argument 1 must be str, not dict\0"
    "count() argument 1 must be str, not byte\0"
    "count() argument 1 must be str, not bool\0"
    "count() argument 1 must be str, not Null\0"
    "encode() argument 'encoding' must be str, not int\0"
    "encode() argument 'encoding' must be str, not flo\0"
    "encode() argument 'encoding' must be str, not list\0"
    "encode() argument 'encoding' must be str, not tup\0"
    "encode() argument 'encoding' must be str, not dict\0"
    "encode() argument 'encoding' must be str, not byte\0"
    "encode() argument 'encoding' must be str, not bool\0"
    "encode\0"
    "endswith() argument 1 must be str, not int\0"
    "endswith() argument 1 must be str, not flo\0"
    "endswith() argument 1 must be str, not dict\0"
    "endswith() argument 1 must be str, not byte\0"
    "endswith() argument 1 must be str, not bool\0"
    "endswith() argument 1 must be str, not Null\0"
    "sufixo\0"
    "find() argument 1 must be str, not int\0"
    "find() argument 1 must be str, not flo\0"
    "find() argument 1 must be str, not list\0"
    "find() argument 1 must be str, not tup\0"
    "find() argument 1 must be str, not dict\0"
    "find() argument 1 must be str, not byte\0"
    "find() argument 1 must be str, not bool\0"
    "find() argument 1 must be str, not Null\0"
    "padrao\0"
    "format\0"
    "*valores\0"
    "format_map() argument 1 must be dict, not int\0"
    "format_map() argument 1 must be dict, not flo\0"
    "format_map() argument 1 must be dict, not str\0"
    "format_map() argument 1 must be dict, not list\0"
    "format_map() argument 1 must be dict, not tup\0"
    "format_map() argument 1 must be dict, not byte\0"
    "format_map() argument 1 must be dict, not bool\0"
    "format_map() argument 1 must be dict, not Null\0"
    "format_map\0"
    "index() argument 1 must be str, not int\0"
    "index() argument 1 must be str, not flo\0"
    "index() argument 1 must be str, not list\0"
    "index() argument 1 must be str, not tup\0"
    "index() argument 1 must be str, not dict\0"
    "index() argument 1 must be str, not byte\0"
    "index() argument 1 must be str, not bool\0"
    "index() argument 1 must be str, not Null\0"
    "isdecimal\0"
    "isidentifier\0"
    "isnumeric\0"
    "isprintable\0"
    "join() argument 1 must be list or tup, not int\0"
    "join() argument 1 must be list or tup, not flo\0"
    "join() argument 1 must be list or tup, not str\0"
    "join() argument 1 must be list or tup, not dict\0"
    "join() argument 1 must be list or tup, not byte\0"
    "join() argument 1 must be list or tup, not bool\0"
    "join() argument 1 must be list or tup, not Null\0"
    "lstrip() argument 1 must be str, not int\0"
    "lstrip() argument 1 must be str, not flo\0"
    "lstrip() argument 1 must be str, not list\0"
    "lstrip() argument 1 must be str, not tup\0"
    "lstrip() argument 1 must be str, not dict\0"
    "lstrip() argument 1 must be str, not byte\0"
    "lstrip() argument 1 must be str, not bool\0"
    "must be str, not int\0"
    "must be str, not flo\0"
    "must be str, not list\0"
    "must be str, not tup\0"
    "must be str, not dict\0"
    "must be str, not byte\0"
    "must be str, not bool\0"
    "must be str, not Null\0"
    "removeprefix() argument 1 must be str, not int\0"
    "removeprefix() argument 1 must be str, not flo\0"
    "removeprefix() argument 1 must be str, not list\0"
    "removeprefix() argument 1 must be str, not tup\0"
    "removeprefix() argument 1 must be str, not dict\0"
    "removeprefix() argument 1 must be str, not byte\0"
    "removeprefix() argument 1 must be str, not bool\0"
    "removeprefix() argument 1 must be str, not Null\0"
    "removesuffix() argument 1 must be str, not int\0"
    "removesuffix() argument 1 must be str, not flo\0"
    "removesuffix() argument 1 must be str, not list\0"
    "removesuffix() argument 1 must be str, not tup\0"
    "removesuffix() argument 1 must be str, not dict\0"
    "removesuffix() argument 1 must be str, not byte\0"
    "removesuffix() argument 1 must be str, not bool\0"
    "removesuffix() argument 1 must be str, not Null\0"
    "old,new,count=Null\0"
    "rfind() argument 1 must be str, not int\0"
    "rfind() argument 1 must be str, not flo\0"
    "rfind() argument 1 must be str, not list\0"
    "rfind() argument 1 must be str, not tup\0"
    "rfind() argument 1 must be str, not dict\0"
    "rfind() argument 1 must be str, not byte\0"
    "rfind() argument 1 must be str, not bool\0"
    "rfind() argument 1 must be str, not Null\0"
    "rindex() argument 1 must be str, not int\0"
    "rindex() argument 1 must be str, not flo\0"
    "rindex() argument 1 must be str, not list\0"
    "rindex() argument 1 must be str, not tup\0"
    "rindex() argument 1 must be str, not dict\0"
    "rindex() argument 1 must be str, not byte\0"
    "rindex() argument 1 must be str, not bool\0"
    "rindex() argument 1 must be str, not Null\0"
    "must be str or Null, not int\0"
    "must be str or Null, not flo\0"
    "must be str or Null, not list\0"
    "must be str or Null, not tup\0"
    "must be str or Null, not dict\0"
    "must be str or Null, not byte\0"
    "must be str or Null, not bool\0"
    "rstrip() argument 1 must be str, not int\0"
    "rstrip() argument 1 must be str, not flo\0"
    "rstrip() argument 1 must be str, not list\0"
    "rstrip() argument 1 must be str, not tup\0"
    "rstrip() argument 1 must be str, not dict\0"
    "rstrip() argument 1 must be str, not byte\0"
    "rstrip() argument 1 must be str, not bool\0"
    "startswith() argument 1 must be str, not int\0"
    "startswith() argument 1 must be str, not flo\0"
    "startswith() argument 1 must be str, not dict\0"
    "startswith() argument 1 must be str, not byte\0"
    "startswith() argument 1 must be str, not bool\0"
    "startswith() argument 1 must be str, not Null\0"
    "prefixo\0"
    "strip() argument 1 must be str, not int\0"
    "strip() argument 1 must be str, not flo\0"
    "strip() argument 1 must be str, not list\0"
    "strip() argument 1 must be str, not tup\0"
    "strip() argument 1 must be str, not dict\0"
    "strip() argument 1 must be str, not byte\0"
    "strip() argument 1 must be str, not bool\0"
    "pattern,repl\0"
    "substr() argument 1 must be int, not flo\0"
    "substr() argument 1 must be int, not str\0"
    "substr() argument 1 must be int, not list\0"
    "substr() argument 1 must be int, not tup\0"
    "substr() argument 1 must be int, not dict\0"
    "substr() argument 1 must be int, not byte\0"
    "substr() argument 1 must be int, not Null\0"
    "substr\0"
    "inicio,tamanho=Null\0"
    "translate() argument 1 must be dict, not int\0"
    "translate() argument 1 must be dict, not flo\0"
    "translate() argument 1 must be dict, not str\0"
    "translate() argument 1 must be dict, not list\0"
    "translate() argument 1 must be dict, not tup\0"
    "translate() argument 1 must be dict, not byte\0"
    "translate() argument 1 must be dict, not bool\0"
    "translate() argument 1 must be dict, not Null\0"
    "tabela\0"
    "RelativePath() argument 1 must be str, not int\0"
    "RelativePath() argument 1 must be str, not flo\0"
    "RelativePath() argument 1 must be str, not list\0"
    "RelativePath() argument 1 must be str, not tup\0"
    "RelativePath() argument 1 must be str, not dict\0"
    "RelativePath() argument 1 must be str, not byte\0"
    "RelativePath() argument 1 must be str, not bool\0"
    "RelativePath() argument 1 must be str, not Null\0"
    "sys\0"
    "RelativePath\0"
    "'list' object is not callable\0"
    "argv\0"
    "executable\0"
    "exit\0"
    "code=Null\0"
    "platform\0"
    "script_dir\0"
    "stderr\0"
    "stdin\0"
    "stdout\0"
    "sys.stderr\0"
    "flush\0"
    "texto,end=Null\0"
    "writeln\0"
    "sys.stdin\0"
    "is_eof\0"
    "raw\0"
    "ligar\0"
    "tamanho=Null\0"
    "sys.stdout\0";
static const PSAridadeBruta AR_TAB[] = {
    { 1, 12, 12, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 1, 18, 18, 26, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 1, 38, 38, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 1, 46, 46, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 55, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 55, 74, 74, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 55, 81, 81, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 88, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 88, 438, 438, 446, 1, 2, { 97, 139, 0, 181, 224, 266, 309, 352, 395 } },
    { 88, 460, 460, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 88, 469, 469, 479, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 88, 486, 486, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 88, 524, 524, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 866, 873, 873, 880, 1, 4, { 533, 574, 0, 615, 657, 698, 740, 782, 824 } },
    { 866, 1231, 1231, 880, 1, 4, { 922, 960, 0, 998, 1037, 1075, 1114, 1153, 1192 } },
    { 866, 1235, 1235, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 866, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 866, 1605, 1605, 880, 1, 4, { 1280, 1320, 0, 1360, 1401, 1441, 1482, 1523, 1564 } },
    { 866, 1928, 1928, 880, 1, 4, { 1611, 1650, 0, 1689, 1729, 1768, 1808, 1848, 1888 } },
    { 866, 2242, 2242, 880, 1, 4, { 1933, 1971, 0, 2009, 2048, 2086, 2125, 2164, 2203 } },
    { 866, 2571, 2571, 2577, 1, 5, { 2246, 2286, 0, 2326, 2367, 2407, 2448, 2489, 2530 } },
    { 866, 2632, 2632, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 866, 2646, 2646, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 2657, 2672, 2672, 2679, 2, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 2657, 2766, 2766, 2773, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 2657, 2783, 2783, 2788, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 2657, 2850, 2850, 2855, 1, 2, { 0, 0, 0, 0, 0, 0, 2805, 0, 0 } },
    { 2657, 2872, 2872, 2877, 1, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 2657, 3259, 3259, 3266, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 2657, 3271, 3271, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 3616, 3628, 3628, 3635, 1, 1, { 3283, 3324, 0, 3365, 3407, 3448, 3490, 3532, 3574 } },
    { 3616, 3971, 3971, 3976, 1, 2, { 3654, 3693, 0, 3732, 3772, 3811, 3851, 3891, 3931 } },
    { 3616, 4372, 4372, 4384, 1, 1, { 3999, 4045, 0, 4091, 4138, 4184, 4231, 4278, 4325 } },
    { 3616, 4393, 4393, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 3616, 4748, 4748, 4756, 1, 1, { 4407, 4449, 0, 4491, 4534, 4576, 4619, 4662, 4705 } },
    { 3616, 5120, 5120, 4384, 1, 1, { 4763, 4807, 0, 4851, 4896, 4940, 4985, 5030, 5075 } },
    { 5130, 3971, 3971, 5141, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5130, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5130, 5461, 5461, 5466, 1, 3, { 5144, 5183, 0, 5222, 5262, 5301, 5341, 5381, 5421 } },
    { 5130, 5491, 5491, 5497, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5130, 5511, 5511, 5518, 0, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5130, 5579, 5579, 5586, 0, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5615, 5461, 5461, 5466, 1, 3, { 5144, 5183, 0, 5222, 5262, 5301, 5341, 5381, 5421 } },
    { 5615, 5491, 5491, 5497, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5615, 5626, 5626, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5615, 2872, 2872, 5631, 1, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5683, 5683, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5715, 5715, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5727, 5727, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5742, 5742, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5756, 5756, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5764, 5764, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5773, 5773, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5675, 5781, 5781, 5696, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 6129, 6137, 6137, 5781, 1, 1, { 5788, 5830, 0, 5872, 5915, 5957, 6000, 6043, 6086 } },
    { 6129, 6470, 6470, 5781, 1, 1, { 6145, 6185, 0, 6225, 6266, 6306, 6347, 6388, 6429 } },
    { 6129, 6480, 6480, 5781, 1, 1, { 6145, 6185, 0, 6225, 6266, 6306, 6347, 6388, 6429 } },
    { 6129, 6486, 6486, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 6129, 5511, 5511, 5781, 1, 1, { 6494, 6535, 0, 6576, 6618, 6659, 6701, 6743, 6785 } },
    { 6129, 7152, 7152, 7158, 1, 2, { 6827, 6867, 0, 6907, 6948, 6988, 7029, 7070, 7111 } },
    { 6129, 7176, 7176, 7180, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7203, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7203, 74, 74, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7203, 81, 81, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7203, 438, 438, 446, 1, 2, { 97, 139, 0, 181, 224, 266, 309, 352, 395 } },
    { 7203, 7218, 7218, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7227, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7227, 438, 438, 446, 1, 2, { 97, 139, 0, 181, 224, 266, 309, 352, 395 } },
    { 7227, 7238, 7238, 7250, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7227, 460, 460, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7227, 469, 469, 479, 0, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 7227, 486, 486, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7227, 7261, 7261, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7227, 524, 524, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 7280, 7280, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 7603, 7603, 7608, 1, 1, { 7286, 7325, 0, 7364, 7404, 7443, 7483, 7523, 7563 } },
    { 7271, 7970, 7970, 7977, 0, 2, { 7616, 7666, 0, 7716, 7767, 7817, 7868, 7919, 0 } },
    { 7271, 873, 873, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 8010, 8010, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 7271, 8331, 8331, 7608, 1, 1, { 8014, 8053, 0, 8092, 8132, 8171, 8211, 8251, 8291 } },
    { 7271, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 7271, 8336, 8336, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 8341, 8341, 8346, 0, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 0 } },
    { 7271, 8351, 8351, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 8360, 8360, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 8647, 8647, 8652, 0, 1, { 8370, 8409, 0, 8448, 8488, 8527, 8567, 8607, 0 } },
    { 7271, 8665, 8665, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 8670, 8670, 8676, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7271, 9060, 9060, 9071, 1, 1, { 8685, 8738, 8791, 0, 0, 8844, 8898, 8952, 9006 } },
    { 9078, 7280, 7280, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9078, 9093, 9093, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 9078, 8010, 8010, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 9078, 8331, 8331, 7608, 1, 1, { 8370, 8409, 0, 8448, 8488, 8527, 8567, 8607, 9106 } },
    { 9078, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 9078, 8647, 8647, 7608, 1, 1, { 8370, 8409, 0, 8448, 8488, 8527, 8567, 8607, 9106 } },
    { 9078, 8665, 8665, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9146, 9157, 9157, 9166, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9146, 9171, 9171, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9146, 9177, 9177, 9182, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9146, 9191, 9191, 9202, 0, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 9252, 9252, 9257, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 9266, 9266, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 8341, 8341, 9547, 0, 1, { 0, 9270, 9309, 9348, 9388, 9427, 9467, 0, 9507 } },
    { 9244, 9859, 9859, 9547, 0, 1, { 0, 9554, 9597, 9640, 9684, 9727, 9771, 0, 9815 } },
    { 9244, 8351, 8351, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 9868, 9868, 9875, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 9890, 9890, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 9901, 9901, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9244, 8670, 8670, 10231, 1, 1, { 9906, 9946, 0, 9986, 10027, 10067, 10108, 10149, 10190 } },
    { 10237, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 10237, 9868, 9868, 10245, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10237, 8647, 8647, 8336, 1, 1, { 8370, 8409, 0, 8448, 8488, 8527, 8567, 8607, 9106 } },
    { 10237, 10258, 10258, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10266, 7280, 7280, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10266, 8010, 8010, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 10266, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 10266, 8647, 8647, 10277, 1, 1, { 8370, 8409, 0, 8448, 8488, 8527, 8567, 8607, 9106 } },
    { 10266, 8665, 8665, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10618, 2672, 2672, 10631, 1, 1, { 10285, 10326, 0, 10367, 10409, 10450, 10492, 10534, 10576 } },
    { 10618, 10953, 10953, 10958, 1, 2, { 10636, 10675, 0, 10714, 10754, 10793, 10833, 10873, 10913 } },
    { 10618, 11302, 11302, 10958, 1, 2, { 10977, 11017, 0, 11057, 11098, 11138, 11179, 11220, 11261 } },
    { 10618, 1231, 1231, 11308, 1, 1, { 922, 960, 0, 998, 1037, 1075, 1114, 1153, 1192 } },
    { 10618, 11312, 11312, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10618, 2766, 2766, 11308, 1, 1, { 11321, 11362, 0, 11403, 11445, 11486, 11528, 11570, 11612 } },
    { 10618, 11684, 11684, 0, 0, -1, { 0, 0, 0, 0, 0, 11654, 0, 0, 0 } },
    { 10618, 2850, 2850, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10618, 11722, 11722, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 11692 } },
    { 10618, 8336, 8336, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 11692 } },
    { 10618, 12094, 12094, 11308, 1, 1, { 11729, 11774, 0, 11819, 11865, 11910, 11956, 12002, 12048 } },
    { 10618, 12430, 12430, 12436, 0, 1, { 12105, 12145, 0, 12185, 12226, 12266, 12307, 12348, 12389 } },
    { 10618, 12445, 12445, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12480, 12489, 12489, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 12450, 0, 0 } },
    { 12480, 9093, 9093, 12878, 1, 1, { 12497, 12544, 0, 12591, 12639, 12686, 12734, 12782, 12830 } },
    { 12480, 7970, 7970, 12887, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12480, 12901, 12901, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 12480, 1231, 1231, 12910, 1, 1, { 922, 960, 0, 998, 1037, 1075, 1114, 1153, 1192 } },
    { 12480, 11312, 11312, 12916, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12480, 11684, 11684, 0, 0, -1, { 0, 0, 0, 0, 0, 11654, 0, 0, 0 } },
    { 12480, 2850, 2850, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12480, 12957, 12957, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 12927, 0 } },
    { 12480, 8647, 8647, 8652, 0, 1, { 8370, 8409, 0, 8448, 8488, 8527, 8567, 8607, 0 } },
    { 12480, 8665, 8665, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12480, 3259, 3259, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12480, 3271, 3271, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12480, 12445, 12445, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 12480, 12960, 12960, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 12964, 12979, 12979, 12988, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12996, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12996, 13009, 13009, 13020, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12996, 2872, 2872, 9166, 1, 1, { 0, 0, 0, 0, 0, 0, 2805, 0, 0 } },
    { 13237, 13246, 13246, 0, 1, 1, { 0, 0, 13029, 13063, 13098, 13132, 13167, 0, 13202 } },
    { 13237, 13250, 13250, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 13257, 13257, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 13266, 13266, 13273, 1, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 13306, 13306, 0, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 13237, 13310, 13310, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 13315, 13315, 0, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 13237, 13437, 13437, 0, 0, 1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 13237, 13442, 13442, 0, 1, 1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 13237, 13452, 13452, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 13702, 13702, 0, 1, 1, { 0, 0, 0, 13459, 13520, 13580, 0, 0, 13641 } },
    { 13237, 13706, 13706, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 13713, 13713, 0, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 13237, 5141, 5141, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 13717, 13717, 0, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 14046, 14046, 0, 0, 1, { 0, 0, 0, 13723, 13804, 13884, 0, 0, 13965 } },
    { 13237, 14153, 14153, 0, 1, 1, { 14050, 14084, 0, 0, 0, 0, 0, 14118, 0 } },
    { 13237, 14157, 14157, 0, 0, 1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 13237, 14439, 14439, 0, 0, 1, { 14162, 14201, 0, 14240, 14280, 14319, 14359, 14399, 0 } },
    { 13237, 14444, 14046, 0, 0, 1, { 0, 0, 0, 13723, 13804, 13884, 0, 0, 13965 } },
    { 13237, 14449, 14449, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 14453, 14453, 0, 1, -1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 13237, 14457, 14457, 0, 1, -1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 13237, 14461, 14461, 0, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 13237, 14782, 14782, 14787, 1, 3, { 14465, 14504, 0, 14543, 14583, 14622, 14662, 14702, 14742 } },
    { 13237, 15213, 15213, 0, 1, 1, { 14816, 14865, 0, 14914, 14964, 15013, 15063, 15113, 15163 } },
    { 13237, 1928, 1928, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 15217, 15217, 15221, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 15240, 15240, 0, 1, 3, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 13237, 15610, 15610, 0, 1, 1, { 15246, 15291, 15336, 0, 15381, 15426, 15472, 15518, 15564 } },
    { 13237, 16000, 16000, 0, 1, 1, { 15620, 15667, 15714, 0, 15761, 15808, 15856, 15904, 15952 } },
    { 13237, 16138, 16138, 0, 1, 1, { 16012, 16043, 0, 0, 0, 0, 0, 16074, 16106 } },
    { 13237, 16397, 16397, 0, 1, 2, { 0, 0, 16147, 16188, 16230, 16271, 16313, 0, 16355 } },
    { 13237, 16677, 16677, 0, 1, 1, { 0, 0, 16403, 16448, 16494, 16539, 16585, 0, 16631 } },
    { 13237, 16683, 16683, 0, 1, 1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 13237, 16690, 16690, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 17020, 17020, 0, 1, 2, { 16694, 16740, 16786, 0, 0, 16832, 16879, 16926, 16973 } },
    { 13237, 17024, 17024, 0, 0, 1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 13237, 17028, 17028, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13237, 17033, 17033, 0, 0, -1, { 13319, 13348, 0, 0, 0, 0, 0, 13377, 13407 } },
    { 17037, 17042, 17042, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 17053, 17053, 17060, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 17037, 17431, 17431, 7176, 1, 1, { 0, 17080, 17138, 17196, 17255, 17313, 0, 0, 17372 } },
    { 17037, 17440, 17440, 17446, 1, 3, { 0, 17080, 17138, 17196, 17255, 17313, 0, 0, 17372 } },
    { 17037, 7970, 7970, 7977, 0, 2, { 7616, 7666, 0, 7716, 7767, 7817, 7868, 7919, 0 } },
    { 17037, 17831, 17831, 17840, 1, 3, { 17468, 17528, 17588, 0, 0, 17648, 0, 17709, 17770 } },
    { 17037, 17865, 17865, 17876, 0, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 0 } },
    { 17037, 17886, 17886, 17446, 1, 3, { 0, 17080, 17138, 17196, 17255, 17313, 0, 0, 17372 } },
    { 17037, 17891, 17891, 7176, 1, 1, { 0, 17080, 17138, 17196, 17255, 17313, 0, 0, 17372 } },
    { 17037, 13713, 13713, 18102, 0, 2, { 17895, 17929, 0, 17963, 17998, 18032, 0, 18067, 0 } },
    { 17037, 18127, 18127, 17446, 1, 3, { 0, 17080, 17138, 17196, 17255, 17313, 0, 0, 17372 } },
    { 17037, 18133, 18133, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18141, 18141, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18149, 18149, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18157, 18157, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18165, 18165, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18173, 18173, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18181, 18181, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18189, 18189, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18495, 18495, 18500, 1, 1, { 18197, 18256, 0, 0, 0, 18315, 0, 18375, 18435 } },
    { 17037, 14153, 14153, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18506, 18506, 17060, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 17037, 18512, 18512, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18815, 18815, 18822, 0, 1, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 0 } },
    { 17037, 18833, 18833, 18843, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18894, 18894, 18904, 1, 1, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 18851 } },
    { 17037, 18908, 18908, 18921, 1, 1, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 18851 } },
    { 17037, 18923, 18923, 18921, 1, 1, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 18851 } },
    { 17037, 18936, 18936, 18944, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 18961, 18961, 17446, 1, 3, { 0, 17080, 17138, 17196, 17255, 17313, 0, 0, 17372 } },
    { 17037, 18967, 18967, 17446, 1, 3, { 0, 17080, 17138, 17196, 17255, 17313, 0, 0, 17372 } },
    { 17037, 18974, 18974, 17060, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 17037, 18980, 18980, 18904, 1, 1, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 18851 } },
    { 17037, 18991, 18991, 18998, 0, 2, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 0 } },
    { 17037, 19019, 19019, 18822, 0, 1, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 0 } },
    { 17037, 7152, 7152, 18998, 0, 2, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 0 } },
    { 17037, 19026, 19026, 19037, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 19427, 19427, 19438, 1, 3, { 19052, 19114, 19176, 0, 0, 19238, 0, 19301, 19364 } },
    { 17037, 19464, 19464, 18822, 0, 1, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 0 } },
    { 17037, 19470, 19470, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 19479, 19479, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 19485, 19485, 19495, 1, 2, { 18518, 18560, 18602, 18644, 18687, 18729, 0, 18772, 0 } },
    { 17037, 19514, 19514, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17037, 19520, 19520, 19526, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 7280, 19874, 19874, 19881, 1, 1, { 19534, 19576, 19618, 19660, 19703, 19745, 0, 19788, 19831 } },
    { 7280, 20230, 20230, 18500, 1, 1, { 19883, 19932, 19981, 0, 0, 20030, 20080, 20130, 20180 } },
    { 7280, 20602, 20602, 20613, 1, 1, { 20237, 20282, 0, 20327, 20373, 20418, 20464, 20510, 20556 } },
    { 7280, 20940, 20940, 20613, 1, 1, { 20615, 20655, 0, 20695, 20736, 20776, 20817, 20858, 20899 } },
    { 7280, 20948, 20948, 20956, 1, 3, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 7280, 1231, 1231, 20985, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7280, 13713, 13713, 19881, 1, 1, { 20989, 21028, 21067, 21106, 21146, 21185, 0, 21225, 21265 } },
    { 7280, 21456, 21456, 21460, 0, 1, { 0, 21305, 0, 0, 0, 21342, 0, 21380, 21418 } },
    { 7280, 21799, 21799, 21805, 1, 3, { 21467, 21508, 21549, 21590, 21632, 21673, 0, 21715, 21757 } },
    { 7280, 22157, 22157, 22163, 1, 2, { 21825, 21866, 21907, 21948, 21990, 22031, 0, 22073, 22115 } },
    { 7280, 22520, 22520, 19881, 1, 1, { 22180, 22222, 22264, 22306, 22349, 22391, 0, 22434, 22477 } },
    { 7280, 22527, 22527, 22531, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 22944, 22956, 22956, 0, 1, 1, { 22543, 22587, 22631, 22675, 22720, 22764, 22809, 22854, 22899 } },
    { 22944, 23364, 23364, 0, 1, 1, { 22963, 23007, 23051, 23095, 23140, 23184, 23229, 23274, 23319 } },
    { 22944, 23772, 23772, 0, 1, 1, { 23371, 23415, 23459, 23503, 23548, 23592, 23637, 23682, 23727 } },
    { 22944, 24189, 24189, 0, 1, 1, { 23779, 23824, 23869, 23914, 23960, 24005, 24051, 24097, 24143 } },
    { 22944, 24197, 24197, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24208, 24213, 24213, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24208, 24222, 24222, 24227, 0, 3, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 0 } },
    { 24208, 24261, 24261, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24208, 24271, 24271, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24208, 24275, 24275, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24208, 24280, 24280, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24208, 24290, 24290, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24208, 24303, 24303, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 9171, 9171, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 17431, 17431, 12910, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 7603, 7603, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 1231, 1231, 24309, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 17891, 17891, 12910, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 24328, 24328, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 24334, 24334, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 14153, 14153, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 24339, 24339, 24309, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 24683, 24683, 24690, 1, 1, { 24343, 24385, 24427, 24469, 24512, 0, 24554, 24597, 24640 } },
    { 13437, 24696, 24696, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13437, 24702, 24702, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24709, 14439, 14439, 24716, 0, 1, { 14162, 14201, 0, 14240, 14280, 14319, 14359, 14399, 0 } },
    { 25083, 25088, 25088, 10231, 1, 1, { 24726, 24770, 0, 24814, 24859, 24903, 24948, 24993, 25038 } },
    { 25083, 25098, 25098, 25108, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25083, 25113, 25113, 25119, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25083, 25145, 25145, 25151, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25083, 25157, 25157, 25108, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25164, 866, 866, 25171, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25164, 25259, 25259, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25164, 2657, 2657, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25164, 25656, 25656, 25661, 0, -1, { 25273, 25315, 25357, 25399, 25442, 25484, 25527, 25570, 25613 } },
    { 25164, 25718, 25718, 9166, 1, 1, { 0, 0, 0, 0, 0, 0, 2805, 0, 0 } },
    { 25164, 26059, 26059, 26066, 1, 2, { 25726, 25767, 0, 25808, 25850, 25891, 25933, 25975, 26017 } },
    { 25164, 26091, 26091, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 2850, 26302, 26302, 12445, 1, 1, { 26099, 26139, 0, 0, 0, 0, 26179, 26220, 26261 } },
    { 2850, 26308, 26308, 24696, 1, 2, { 0, 0, 0, 0, 0, 0, 2805, 0, 0 } },
    { 26318, 25113, 25113, 26322, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26318, 26335, 26335, 26339, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 26369, 26369, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 9171, 9171, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 17431, 17431, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 7603, 7603, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 17440, 17440, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 26728, 26728, 26735, 1, 1, { 26381, 26430, 26479, 0, 0, 26528, 26578, 26628, 26678 } },
    { 14157, 17891, 17891, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 18127, 18127, 26741, 1, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 26763, 26763, 26770, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 14153, 14153, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 24339, 24339, 26777, 0, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 14157, 26782, 26782, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 26789, 26789, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 14157, 26797, 26797, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26802, 3616, 3616, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26802, 5130, 5130, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26802, 5615, 5615, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 7271, 7271, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 27135, 27135, 8336, 1, 1, { 26810, 26850, 0, 26890, 26931, 26971, 27012, 27053, 27094 } },
    { 26807, 27450, 27450, 27454, 1, 2, { 27141, 27179, 0, 27217, 27256, 27294, 27333, 27372, 27411 } },
    { 26807, 7603, 7603, 27476, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 27484, 27484, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 27786, 27786, 12436, 0, 1, { 27488, 27530, 0, 27572, 27615, 27657, 27700, 27743, 0 } },
    { 26807, 28127, 28127, 8336, 1, 1, { 27794, 27835, 0, 27876, 27918, 27959, 28001, 28043, 28085 } },
    { 26807, 28467, 28467, 28474, 1, 2, { 28134, 28175, 0, 28216, 28258, 28299, 28341, 28383, 28425 } },
    { 26807, 28808, 28808, 6486, 1, 1, { 28491, 28530, 0, 28569, 28609, 28648, 28688, 28728, 28768 } },
    { 26807, 28813, 28813, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 29145, 29145, 8336, 1, 1, { 28820, 28860, 0, 28900, 28941, 28981, 29022, 29063, 29104 } },
    { 26807, 29484, 29484, 8336, 1, 1, { 29151, 29192, 0, 29233, 29275, 29316, 29358, 29400, 29442 } },
    { 26807, 29840, 29840, 29849, 1, 2, { 29491, 29534, 0, 29577, 29621, 29664, 29708, 29752, 29796 } },
    { 26807, 30165, 30165, 24716, 0, 1, { 29864, 29901, 0, 29938, 29976, 30013, 30051, 30089, 30127 } },
    { 26807, 30493, 30493, 30499, 1, 2, { 30168, 30208, 0, 30248, 30289, 30329, 30370, 30411, 30452 } },
    { 26807, 8331, 8331, 27476, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 30867, 30867, 1275, 1, 1, { 30518, 30561, 0, 30604, 30648, 30691, 30735, 30779, 30823 } },
    { 26807, 31241, 31241, 1275, 1, 1, { 30876, 30921, 0, 30966, 31012, 31057, 31103, 31149, 31195 } },
    { 26807, 31601, 31601, 31610, 1, 2, { 31252, 31295, 0, 31338, 31382, 31425, 31469, 31513, 31557 } },
    { 26807, 31629, 31629, 27476, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 31961, 31961, 31967, 1, 2, { 31636, 31676, 0, 31716, 31757, 31797, 31838, 31879, 31920 } },
    { 26807, 32263, 32263, 32267, 1, 3, { 31983, 32029, 0, 0, 0, 32075, 32122, 32169, 32216 } },
    { 26807, 8665, 8665, 8336, 1, 1, { 32296, 32335, 0, 32374, 32414, 32453, 32493, 32533, 32573 } },
    { 26807, 32613, 32613, 32618, 0, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26807, 32639, 32639, 32649, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32676, 32683, 32683, 32691, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32676, 12430, 12430, 32780, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32810, 32817, 32817, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32810, 32833, 32833, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32810, 32849, 32849, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32810, 32865, 32865, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32810, 32881, 32881, 32888, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32810, 26335, 26335, 32949, 1, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32810, 9177, 9177, 33047, 1, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 33483, 33489, 33489, 6486, 1, 1, { 33142, 33184, 0, 33226, 33269, 33311, 33354, 33397, 33440 } },
    { 33483, 33830, 33830, 6486, 1, 1, { 33497, 33538, 0, 33579, 33621, 33662, 33704, 33746, 33788 } },
    { 33483, 6137, 6137, 33837, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 33483, 6470, 6470, 33837, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 33483, 6480, 6480, 33837, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 33483, 5511, 5511, 33837, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 33483, 7152, 7152, 33852, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 33483, 7176, 7176, 33881, 3, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26091, 873, 873, 33912, 1, -1, { 533, 574, 0, 615, 657, 698, 740, 782, 824 } },
    { 26091, 1231, 1231, 33912, 1, -1, { 922, 960, 0, 998, 1037, 1075, 1114, 1153, 1192 } },
    { 26091, 34327, 34327, 34332, 1, -1, { 34010, 34049, 0, 34088, 34128, 34167, 34207, 34247, 34287 } },
    { 26091, 1605, 1605, 33912, 1, -1, { 1280, 1320, 0, 1360, 1401, 1441, 1482, 1523, 1564 } },
    { 26091, 1928, 1928, 33912, 1, -1, { 1611, 1650, 0, 1689, 1729, 1768, 1808, 1848, 1888 } },
    { 26091, 2242, 2242, 33912, 1, -1, { 1933, 1971, 0, 2009, 2048, 2086, 2125, 2164, 2203 } },
    { 26091, 34727, 34727, 12960, 1, 1, { 34362, 34407, 0, 34452, 34498, 34543, 34589, 34635, 34681 } },
    { 34738, 34745, 34745, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35085, 35085, 35090, 1, 1, { 34752, 34799, 34846, 0, 0, 34893, 34941, 34989, 35037 } },
    { 34738, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 32683, 32683, 35090, 1, 1, { 35098, 35148, 35198, 0, 0, 35248, 35299, 35350, 35401 } },
    { 34738, 35827, 35827, 35090, 1, 1, { 35452, 35505, 35558, 0, 0, 35611, 35665, 35719, 35773 } },
    { 34738, 35838, 35838, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35845, 35845, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35849, 35849, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35856, 35856, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35863, 35863, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35875, 35875, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35887, 35887, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35899, 35899, 35910, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35936, 35936, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35947, 35947, 35954, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35967, 35967, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 35973, 35973, 35978, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 34738, 35997, 35997, 35978, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 34738, 2872, 2872, 36006, 1, 2, { 18518, 18560, 0, 18644, 18687, 18729, 0, 18772, 18851 } },
    { 34738, 36022, 36022, 36006, 1, 2, { 18518, 18560, 0, 18644, 18687, 18729, 0, 18772, 18851 } },
    { 34738, 36030, 36030, 36037, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 36061, 36061, 36073, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 36078, 36078, 36089, 3, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34738, 36109, 36109, 36120, 1, 1, { 0, 0, 2961, 3010, 3060, 3109, 3159, 0, 0 } },
    { 34738, 36128, 36128, 36137, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 34738, 17028, 17028, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36149, 36149, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36157, 36157, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36166, 36166, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36176, 36176, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36184, 36184, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36194, 36194, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36208, 36208, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36215, 36215, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36228, 36228, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36243, 36243, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36258, 36258, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36269, 36269, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36281, 36281, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36292, 36292, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36309, 36309, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36325, 36325, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36338, 36338, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36349, 36349, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36361, 36361, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36373, 36373, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36385, 36385, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36397, 36397, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36415, 36415, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36434, 36434, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36452, 36452, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36469, 36469, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36476, 36476, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36490, 36490, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36503, 36503, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36511, 36511, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36520, 36520, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36530, 36530, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36542, 36542, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36551, 36551, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36563, 36563, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36573, 36573, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36588, 36588, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36603, 36603, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36611, 36611, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36621, 36621, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36629, 36629, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36640, 36640, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36649, 36649, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36664, 36664, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36676, 36676, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36687, 36687, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36697, 36697, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36710, 36710, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36723, 36723, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36732, 36732, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36745, 36745, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36755, 36755, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36768, 36768, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36778, 36778, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36790, 36790, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36803, 36803, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36816, 36816, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36826, 36826, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36838, 36838, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36846, 36846, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36858, 36858, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36871, 36871, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 36885, 36885, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 37321, 37321, 37339, 1, 3, { 36897, 36957, 37017, 0, 0, 37077, 37138, 37199, 37260 } },
    { 36141, 37776, 37776, 37790, 1, 3, { 37380, 37436, 37492, 0, 0, 37548, 37605, 37662, 37719 } },
    { 36141, 37827, 37827, 37839, 2, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 37893, 37893, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 37911, 37911, 37919, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 38318, 38318, 35090, 1, 1, { 37929, 37977, 0, 38025, 38074, 38122, 38171, 38220, 38269 } },
    { 36141, 38721, 38721, 38735, 1, 1, { 38332, 38380, 0, 38428, 38477, 38525, 38574, 38623, 38672 } },
    { 36141, 39157, 39157, 38735, 1, 1, { 38744, 38795, 0, 38846, 38898, 38949, 39001, 39053, 39105 } },
    { 36141, 39174, 39174, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 39186, 39186, 39198, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 39615, 39615, 39630, 1, 1, { 39218, 39267, 0, 39316, 39366, 39415, 39465, 39515, 39565 } },
    { 36141, 40032, 40032, 40046, 1, 2, { 39643, 39691, 0, 39739, 39788, 39836, 39885, 39934, 39983 } },
    { 36141, 40076, 40076, 40090, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 36141, 40113, 40113, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 40132, 40132, 40138, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 36141, 40140, 40140, 40138, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 36141, 40146, 40146, 40161, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 36141, 40170, 40170, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 40580, 40580, 40595, 1, 1, { 40183, 40232, 0, 40281, 40331, 40380, 40430, 40480, 40530 } },
    { 36141, 40960, 40960, 40970, 1, 1, { 40603, 40647, 0, 40691, 40736, 40780, 40825, 40870, 40915 } },
    { 36141, 40980, 40980, 40990, 1, 1, { 18518, 18560, 0, 18644, 18687, 18729, 0, 18772, 18851 } },
    { 36141, 41000, 41000, 41010, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 41035, 41035, 41045, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 41070, 41070, 40138, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 36141, 41076, 41076, 40138, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 36141, 41082, 41082, 36120, 1, 1, { 0, 0, 2961, 3010, 3060, 3109, 3159, 0, 0 } },
    { 36141, 34738, 34738, 41100, 0, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 36141, 41133, 41133, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 41485, 32683, 32683, 41493, 1, 1, { 41144, 41186, 0, 41228, 41271, 41313, 41356, 41399, 41442 } },
    { 16690, 17042, 17042, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 41502, 41502, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 17053, 17053, 41511, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 16690, 17431, 17431, 7176, 1, 1, { 41531, 41574, 0, 41617, 41661, 41704, 41748, 41792, 41836 } },
    { 16690, 17440, 17440, 17446, 1, 3, { 41880, 41920, 0, 41960, 42001, 42041, 42082, 42123, 42164 } },
    { 16690, 42559, 42559, 7977, 0, 2, { 42205, 42255, 0, 42305, 42356, 42406, 42457, 42508, 0 } },
    { 16690, 17831, 17831, 42828, 1, 1, { 42566, 42609, 0, 0, 0, 42652, 42696, 42740, 42784 } },
    { 16690, 17865, 17865, 17876, 0, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 16690, 17886, 17886, 17446, 1, 3, { 42835, 42874, 0, 42913, 42953, 42992, 43032, 43072, 43112 } },
    { 16690, 6137, 6137, 43152, 1, 1, { 5788, 5830, 0, 5872, 5915, 5957, 6000, 6043, 6086 } },
    { 16690, 43159, 43159, 43166, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 43547, 43547, 13437, 1, 1, { 43175, 43221, 43267, 43313, 43360, 0, 43406, 43453, 43500 } },
    { 16690, 1231, 1231, 12916, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 11312, 11312, 12916, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 17891, 17891, 7176, 1, 1, { 41531, 41574, 0, 41617, 41661, 41704, 41748, 41792, 41836 } },
    { 16690, 18127, 18127, 17446, 1, 3, { 43558, 43598, 0, 43638, 43679, 43719, 43760, 43801, 43842 } },
    { 16690, 18133, 18133, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18141, 18141, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18149, 18149, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 43883, 43883, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18157, 18157, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 43893, 43893, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18165, 18165, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 43906, 43906, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 43916, 43916, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18173, 18173, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18181, 18181, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18189, 18189, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18495, 18495, 18500, 1, 1, { 43928, 43975, 44022, 0, 0, 44069, 44117, 44165, 44213 } },
    { 16690, 14153, 14153, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18506, 18506, 41511, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 16690, 18512, 18512, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18815, 18815, 18822, 0, 1, { 44261, 44302, 0, 44343, 44385, 44426, 44468, 44510, 0 } },
    { 16690, 18833, 18833, 18843, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 6480, 6480, 43152, 1, 1, { 6145, 6185, 0, 6225, 6266, 6306, 6347, 6388, 6429 } },
    { 16690, 18894, 18894, 18904, 1, 1, { 44552, 44573, 0, 44594, 44616, 44637, 44659, 44681, 44703 } },
    { 16690, 18908, 18908, 18921, 1, 1, { 44725, 44772, 0, 44819, 44867, 44914, 44962, 45010, 45058 } },
    { 16690, 18923, 18923, 18921, 1, 1, { 45106, 45153, 0, 45200, 45248, 45295, 45343, 45391, 45439 } },
    { 16690, 18936, 18936, 45487, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 18961, 18961, 17446, 1, 3, { 45506, 45546, 0, 45586, 45627, 45667, 45708, 45749, 45790 } },
    { 16690, 18967, 18967, 17446, 1, 3, { 45831, 45872, 0, 45913, 45955, 45996, 46038, 46080, 46122 } },
    { 16690, 18974, 18974, 41511, 1, 2, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 16690, 18980, 18980, 18904, 1, 1, { 44552, 44573, 0, 44594, 44616, 44637, 44659, 44681, 44703 } },
    { 16690, 18991, 18991, 18998, 0, 2, { 46164, 46193, 0, 46222, 46252, 46281, 46311, 46341, 0 } },
    { 16690, 19019, 19019, 18822, 0, 1, { 46371, 46412, 0, 46453, 46495, 46536, 46578, 46620, 0 } },
    { 16690, 7152, 7152, 18998, 0, 2, { 46164, 46193, 0, 46222, 46252, 46281, 46311, 46341, 0 } },
    { 16690, 19026, 19026, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 19427, 19427, 46936, 1, 1, { 46662, 46707, 0, 0, 0, 46752, 46798, 46844, 46890 } },
    { 16690, 19464, 19464, 18822, 0, 1, { 46944, 46984, 0, 47024, 47065, 47105, 47146, 47187, 0 } },
    { 16690, 7176, 7176, 47228, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 47532, 47532, 47539, 1, 2, { 0, 47241, 47282, 47323, 47365, 47406, 47448, 0, 47490 } },
    { 16690, 19470, 19470, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 19479, 19479, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 19485, 19485, 47923, 1, 1, { 47559, 47604, 47649, 47694, 47740, 0, 47785, 47831, 47877 } },
    { 16690, 19514, 19514, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16690, 19520, 19520, 19526, 1, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 48311, 48315, 48315, 1275, 1, 1, { 47930, 47977, 0, 48024, 48072, 48119, 48167, 48215, 48263 } },
    { 48311, 48358, 48358, 0, 0, -1, { 0, 0, 0, 48328, 0, 0, 0, 0, 0 } },
    { 48311, 48363, 48363, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 48311, 48374, 48374, 48379, 0, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 0 } },
    { 48311, 48389, 48389, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48311, 48398, 48398, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 48311, 48409, 48409, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48311, 48416, 48416, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48311, 48422, 48422, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48429, 48440, 48440, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48429, 8670, 8670, 48446, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48429, 48461, 8670, 10231, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48469, 48479, 48479, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48469, 48486, 48486, 48490, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48469, 8341, 8341, 48496, 0, 1, { 0, 2912, 2961, 3010, 3060, 3109, 3159, 0, 3209 } },
    { 48469, 8351, 8351, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48509, 48440, 48440, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48509, 8670, 8670, 48446, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 48509, 48461, 8670, 10231, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17024, 17431, 17431, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17024, 17440, 17440, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17024, 17891, 17891, 26376, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17024, 18127, 18127, 26741, 1, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 17024, 14153, 14153, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
};
