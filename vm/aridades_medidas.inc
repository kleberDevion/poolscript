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
    "Object of type byte is not JSON serializable\0"
    "json\0"
    "data,status=Null\0"
    "send\0"
    "text,status=Null\0"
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
    "decode\0"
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
    "decode() argument 'encoding' must be str, not int\0"
    "decode() argument 'encoding' must be str, not flo\0"
    "decode() argument 'encoding' must be str, not list\0"
    "decode() argument 'encoding' must be str, not tup\0"
    "decode() argument 'encoding' must be str, not dict\0"
    "decode() argument 'encoding' must be str, not byte\0"
    "decode() argument 'encoding' must be str, not bool\0"
    "encoding=\"utf-8\",errors=\"strict\"\0"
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
    "key=Null\0"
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
    "query\0"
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
    "stderr\0"
    "stdin\0"
    "stdout\0"
    "sys.stderr\0"
    "flush\0"
    "texto,end=Null\0"
    "writeln\0"
    "sys.stdin\0"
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
    { 2657, 2828, 2828, 2833, 1, 2, { 0, 0, 0, 0, 0, 0, 2783, 0, 0 } },
    { 2657, 2850, 2850, 2855, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 2657, 3219, 3219, 3226, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 2657, 3231, 3231, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 3576, 3588, 3588, 3595, 1, 1, { 3243, 3284, 0, 3325, 3367, 3408, 3450, 3492, 3534 } },
    { 3576, 3931, 3931, 3936, 1, 2, { 3614, 3653, 0, 3692, 3732, 3771, 3811, 3851, 3891 } },
    { 3576, 4332, 4332, 4344, 1, 1, { 3959, 4005, 0, 4051, 4098, 4144, 4191, 4238, 4285 } },
    { 3576, 4353, 4353, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 3576, 4708, 4708, 4716, 1, 1, { 4367, 4409, 0, 4451, 4494, 4536, 4579, 4622, 4665 } },
    { 3576, 5080, 5080, 4344, 1, 1, { 4723, 4767, 0, 4811, 4856, 4900, 4945, 4990, 5035 } },
    { 5090, 3931, 3931, 5101, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5090, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5090, 5421, 5421, 5426, 1, 3, { 5104, 5143, 0, 5182, 5222, 5261, 5301, 5341, 5381 } },
    { 5090, 5451, 5451, 5457, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5090, 5471, 5471, 5478, 0, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5090, 5539, 5539, 5546, 0, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5575, 5421, 5421, 5426, 1, 3, { 5104, 5143, 0, 5182, 5222, 5261, 5301, 5341, 5381 } },
    { 5575, 5451, 5451, 5457, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5575, 5586, 5586, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5575, 2850, 2850, 5591, 1, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5643, 5643, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5675, 5675, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5687, 5687, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5702, 5702, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5716, 5716, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5724, 5724, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5733, 5733, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 5635, 5741, 5741, 5656, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 6089, 6097, 6097, 5741, 1, 1, { 5748, 5790, 0, 5832, 5875, 5917, 5960, 6003, 6046 } },
    { 6089, 6430, 6430, 5741, 1, 1, { 6105, 6145, 0, 6185, 6226, 6266, 6307, 6348, 6389 } },
    { 6089, 6440, 6440, 5741, 1, 1, { 6105, 6145, 0, 6185, 6226, 6266, 6307, 6348, 6389 } },
    { 6089, 6446, 6446, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 6089, 5471, 5471, 5741, 1, 1, { 6454, 6495, 0, 6536, 6578, 6619, 6661, 6703, 6745 } },
    { 6089, 7112, 7112, 7118, 1, 2, { 6787, 6827, 0, 6867, 6908, 6948, 6989, 7030, 7071 } },
    { 6089, 7136, 7136, 7140, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7163, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7163, 74, 74, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7163, 81, 81, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7163, 438, 438, 446, 1, 2, { 97, 139, 0, 181, 224, 266, 309, 352, 395 } },
    { 7163, 7178, 7178, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7187, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7187, 438, 438, 446, 1, 2, { 97, 139, 0, 181, 224, 266, 309, 352, 395 } },
    { 7187, 7198, 7198, 7210, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7187, 460, 460, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7187, 469, 469, 479, 0, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 7187, 486, 486, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7187, 7221, 7221, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7187, 524, 524, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 7240, 7240, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 7563, 7563, 7568, 1, 1, { 7246, 7285, 0, 7324, 7364, 7403, 7443, 7483, 7523 } },
    { 7231, 873, 873, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 7576, 7576, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 7231, 7897, 7897, 7568, 1, 1, { 7580, 7619, 0, 7658, 7698, 7737, 7777, 7817, 7857 } },
    { 7231, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 7231, 7902, 7902, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 7907, 7907, 7912, 0, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 0 } },
    { 7231, 7917, 7917, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 7926, 7926, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 8213, 8213, 8218, 0, 1, { 7936, 7975, 0, 8014, 8054, 8093, 8133, 8173, 0 } },
    { 7231, 8231, 8231, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 8236, 8236, 8242, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7231, 8626, 8626, 8637, 1, 1, { 8251, 8304, 8357, 0, 0, 8410, 8464, 8518, 8572 } },
    { 8644, 7240, 7240, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8644, 8659, 8659, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 8644, 7576, 7576, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 8644, 7897, 7897, 7568, 1, 1, { 7936, 7975, 0, 8014, 8054, 8093, 8133, 8173, 8672 } },
    { 8644, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 8644, 8213, 8213, 7568, 1, 1, { 7936, 7975, 0, 8014, 8054, 8093, 8133, 8173, 8672 } },
    { 8644, 8231, 8231, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8712, 8723, 8723, 8732, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8712, 8737, 8737, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8712, 8743, 8743, 8748, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8712, 8757, 8757, 8768, 0, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 8818, 8818, 8823, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 8832, 8832, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 7907, 7907, 9113, 0, 1, { 0, 8836, 8875, 8914, 8954, 8993, 9033, 0, 9073 } },
    { 8810, 9425, 9425, 9113, 0, 1, { 0, 9120, 9163, 9206, 9250, 9293, 9337, 0, 9381 } },
    { 8810, 7917, 7917, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 9434, 9434, 9441, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 9456, 9456, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 9467, 9467, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 8810, 8236, 8236, 9797, 1, 1, { 9472, 9512, 0, 9552, 9593, 9633, 9674, 9715, 9756 } },
    { 9803, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 9803, 9434, 9434, 9811, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9803, 8213, 8213, 7902, 1, 1, { 7936, 7975, 0, 8014, 8054, 8093, 8133, 8173, 8672 } },
    { 9803, 9824, 9824, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9832, 7240, 7240, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 9832, 7576, 7576, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 9832, 1275, 1275, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 9832, 8213, 8213, 9843, 1, 1, { 7936, 7975, 0, 8014, 8054, 8093, 8133, 8173, 8672 } },
    { 9832, 8231, 8231, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10184, 2672, 2672, 10197, 1, 1, { 9851, 9892, 0, 9933, 9975, 10016, 10058, 10100, 10142 } },
    { 10184, 10519, 10519, 10524, 1, 2, { 10202, 10241, 0, 10280, 10320, 10359, 10399, 10439, 10479 } },
    { 10184, 10868, 10868, 10524, 1, 2, { 10543, 10583, 0, 10623, 10664, 10704, 10745, 10786, 10827 } },
    { 10184, 1231, 1231, 10874, 1, 1, { 922, 960, 0, 998, 1037, 1075, 1114, 1153, 1192 } },
    { 10184, 10878, 10878, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10184, 2766, 2766, 10874, 1, 1, { 10887, 10928, 0, 10969, 11011, 11052, 11094, 11136, 11178 } },
    { 10184, 11250, 11250, 0, 0, -1, { 0, 0, 0, 0, 0, 11220, 0, 0, 0 } },
    { 10184, 2828, 2828, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 10184, 11288, 11288, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 11258 } },
    { 10184, 7902, 7902, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 11258 } },
    { 10184, 11660, 11660, 10874, 1, 1, { 11295, 11340, 0, 11385, 11431, 11476, 11522, 11568, 11614 } },
    { 10184, 11671, 11671, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 11706, 11715, 11715, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 11676, 0, 0 } },
    { 11706, 8659, 8659, 12104, 1, 1, { 11723, 11770, 0, 11817, 11865, 11912, 11960, 12008, 12056 } },
    { 11706, 12113, 12113, 12120, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 11706, 12134, 12134, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 11706, 1231, 1231, 12143, 1, 1, { 922, 960, 0, 998, 1037, 1075, 1114, 1153, 1192 } },
    { 11706, 10878, 10878, 12149, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 11706, 11250, 11250, 0, 0, -1, { 0, 0, 0, 0, 0, 11220, 0, 0, 0 } },
    { 11706, 2828, 2828, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 11706, 12190, 12190, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 12160, 0 } },
    { 11706, 8213, 8213, 8218, 0, 1, { 7936, 7975, 0, 8014, 8054, 8093, 8133, 8173, 0 } },
    { 11706, 8231, 8231, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 11706, 3219, 3219, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 11706, 3231, 3231, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 11706, 11671, 11671, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 11706, 12193, 12193, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 12197, 12212, 12212, 12221, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12229, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12229, 12242, 12242, 12253, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12229, 2850, 2850, 8732, 1, 1, { 0, 0, 0, 0, 0, 0, 2783, 0, 0 } },
    { 12470, 12479, 12479, 0, 1, 1, { 0, 0, 12262, 12296, 12331, 12365, 12400, 0, 12435 } },
    { 12470, 12483, 12483, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 12490, 12490, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 12499, 12499, 12506, 1, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 12539, 12539, 0, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 12470, 12543, 12543, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 12548, 12548, 0, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 12470, 12670, 12670, 0, 0, 1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 12470, 12675, 12675, 0, 1, 1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 12470, 12685, 12685, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 12935, 12935, 0, 1, 1, { 0, 0, 0, 12692, 12753, 12813, 0, 0, 12874 } },
    { 12470, 12939, 12939, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 12946, 12946, 0, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 12470, 5101, 5101, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 12950, 12950, 0, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 13279, 13279, 0, 0, 1, { 0, 0, 0, 12956, 13037, 13117, 0, 0, 13198 } },
    { 12470, 13386, 13386, 0, 1, 1, { 13283, 13317, 0, 0, 0, 0, 0, 13351, 0 } },
    { 12470, 13390, 13390, 0, 0, 1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 12470, 13672, 13672, 0, 0, 1, { 13395, 13434, 0, 13473, 13513, 13552, 13592, 13632, 0 } },
    { 12470, 13677, 13279, 0, 0, 1, { 0, 0, 0, 12956, 13037, 13117, 0, 0, 13198 } },
    { 12470, 13682, 13682, 0, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 13686, 13686, 0, 1, -1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 12470, 13690, 13690, 0, 1, -1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 12470, 13694, 13694, 0, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 12470, 14015, 14015, 14020, 1, 3, { 13698, 13737, 0, 13776, 13816, 13855, 13895, 13935, 13975 } },
    { 12470, 14446, 14446, 0, 1, 1, { 14049, 14098, 0, 14147, 14197, 14246, 14296, 14346, 14396 } },
    { 12470, 1928, 1928, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 14450, 14450, 14454, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 14473, 14473, 0, 1, 3, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 12470, 14843, 14843, 0, 1, 1, { 14479, 14524, 14569, 0, 14614, 14659, 14705, 14751, 14797 } },
    { 12470, 15233, 15233, 0, 1, 1, { 14853, 14900, 14947, 0, 14994, 15041, 15089, 15137, 15185 } },
    { 12470, 15371, 15371, 0, 1, 1, { 15245, 15276, 0, 0, 0, 0, 0, 15307, 15339 } },
    { 12470, 15630, 15630, 0, 1, 2, { 0, 0, 15380, 15421, 15463, 15504, 15546, 0, 15588 } },
    { 12470, 15910, 15910, 0, 1, 1, { 0, 0, 15636, 15681, 15727, 15772, 15818, 0, 15864 } },
    { 12470, 15916, 15916, 0, 1, 1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 12470, 15923, 15923, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 16253, 16253, 0, 1, 2, { 15927, 15973, 16019, 0, 0, 16065, 16112, 16159, 16206 } },
    { 12470, 16257, 16257, 0, 0, 1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 12470, 16261, 16261, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12470, 16266, 16266, 0, 0, -1, { 12552, 12581, 0, 0, 0, 0, 0, 12610, 12640 } },
    { 16270, 16275, 16275, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 16286, 16286, 16293, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 16270, 16664, 16664, 7136, 1, 1, { 0, 16313, 16371, 16429, 16488, 16546, 0, 0, 16605 } },
    { 16270, 16673, 16673, 16679, 1, 3, { 0, 16313, 16371, 16429, 16488, 16546, 0, 0, 16605 } },
    { 16270, 12113, 12113, 17055, 0, 2, { 16701, 16751, 0, 16801, 16852, 16902, 16953, 17004, 0 } },
    { 16270, 17451, 17451, 17460, 1, 3, { 17088, 17148, 17208, 0, 0, 17268, 0, 17329, 17390 } },
    { 16270, 17485, 17485, 17496, 0, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 0 } },
    { 16270, 17506, 17506, 16679, 1, 3, { 0, 16313, 16371, 16429, 16488, 16546, 0, 0, 16605 } },
    { 16270, 17511, 17511, 7136, 1, 1, { 0, 16313, 16371, 16429, 16488, 16546, 0, 0, 16605 } },
    { 16270, 12946, 12946, 17722, 0, 2, { 17515, 17549, 0, 17583, 17618, 17652, 0, 17687, 0 } },
    { 16270, 17747, 17747, 16679, 1, 3, { 0, 16313, 16371, 16429, 16488, 16546, 0, 0, 16605 } },
    { 16270, 17753, 17753, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 17761, 17761, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 17769, 17769, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 17777, 17777, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 17785, 17785, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 17793, 17793, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 17801, 17801, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 17809, 17809, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 18115, 18115, 18120, 1, 1, { 17817, 17876, 0, 0, 0, 17935, 0, 17995, 18055 } },
    { 16270, 13386, 13386, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 18126, 18126, 16293, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 16270, 18132, 18132, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 18435, 18435, 18442, 0, 1, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 0 } },
    { 16270, 18453, 18453, 18463, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 18514, 18514, 18524, 1, 1, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 18471 } },
    { 16270, 18528, 18528, 18541, 1, 1, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 18471 } },
    { 16270, 18543, 18543, 18541, 1, 1, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 18471 } },
    { 16270, 18556, 18556, 18564, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 18581, 18581, 16679, 1, 3, { 0, 16313, 16371, 16429, 16488, 16546, 0, 0, 16605 } },
    { 16270, 18587, 18587, 16679, 1, 3, { 0, 16313, 16371, 16429, 16488, 16546, 0, 0, 16605 } },
    { 16270, 18594, 18594, 16293, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 16270, 18600, 18600, 18524, 1, 1, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 18471 } },
    { 16270, 18611, 18611, 18618, 0, 2, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 0 } },
    { 16270, 18639, 18639, 18442, 0, 1, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 0 } },
    { 16270, 7112, 7112, 18618, 0, 2, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 0 } },
    { 16270, 18646, 18646, 18657, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 19047, 19047, 19058, 1, 3, { 18672, 18734, 18796, 0, 0, 18858, 0, 18921, 18984 } },
    { 16270, 19084, 19084, 18442, 0, 1, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 0 } },
    { 16270, 19090, 19090, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 19099, 19099, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 19105, 19105, 19115, 1, 2, { 18138, 18180, 18222, 18264, 18307, 18349, 0, 18392, 0 } },
    { 16270, 19134, 19134, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16270, 19140, 19140, 19146, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 7240, 19494, 19494, 19501, 1, 1, { 19154, 19196, 19238, 19280, 19323, 19365, 0, 19408, 19451 } },
    { 7240, 19850, 19850, 18120, 1, 1, { 19503, 19552, 19601, 0, 0, 19650, 19700, 19750, 19800 } },
    { 7240, 20222, 20222, 20233, 1, 1, { 19857, 19902, 0, 19947, 19993, 20038, 20084, 20130, 20176 } },
    { 7240, 20560, 20560, 20233, 1, 1, { 20235, 20275, 0, 20315, 20356, 20396, 20437, 20478, 20519 } },
    { 7240, 20568, 20568, 20576, 1, 3, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 7240, 1231, 1231, 20605, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 7240, 12946, 12946, 19501, 1, 1, { 20609, 20648, 20687, 20726, 20766, 20805, 0, 20845, 20885 } },
    { 7240, 21076, 21076, 21080, 0, 1, { 0, 20925, 0, 0, 0, 20962, 0, 21000, 21038 } },
    { 7240, 21419, 21419, 21425, 1, 3, { 21087, 21128, 21169, 21210, 21252, 21293, 0, 21335, 21377 } },
    { 7240, 21777, 21777, 21783, 1, 2, { 21445, 21486, 21527, 21568, 21610, 21651, 0, 21693, 21735 } },
    { 7240, 22140, 22140, 19501, 1, 1, { 21800, 21842, 21884, 21926, 21969, 22011, 0, 22054, 22097 } },
    { 7240, 22147, 22147, 22151, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 22564, 22576, 22576, 0, 1, 1, { 22163, 22207, 22251, 22295, 22340, 22384, 22429, 22474, 22519 } },
    { 22564, 22984, 22984, 0, 1, 1, { 22583, 22627, 22671, 22715, 22760, 22804, 22849, 22894, 22939 } },
    { 22564, 23392, 23392, 0, 1, 1, { 22991, 23035, 23079, 23123, 23168, 23212, 23257, 23302, 23347 } },
    { 22564, 23809, 23809, 0, 1, 1, { 23399, 23444, 23489, 23534, 23580, 23625, 23671, 23717, 23763 } },
    { 22564, 23817, 23817, 0, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 23828, 23833, 23833, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 23828, 23842, 23842, 23847, 0, 3, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 0 } },
    { 23828, 23881, 23881, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 23828, 23891, 23891, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 23828, 23895, 23895, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 23828, 23900, 23900, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 23828, 23910, 23910, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 23828, 23923, 23923, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 8737, 8737, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 16664, 16664, 12143, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 7563, 7563, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 1231, 1231, 23929, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 17511, 17511, 12143, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 23948, 23948, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 23954, 23954, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 13386, 13386, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 23959, 23959, 23929, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 24303, 24303, 24310, 1, 1, { 23963, 24005, 24047, 24089, 24132, 0, 24174, 24217, 24260 } },
    { 12670, 24316, 24316, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 12670, 24322, 24322, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24329, 13672, 13672, 24336, 0, 1, { 13395, 13434, 0, 13473, 13513, 13552, 13592, 13632, 0 } },
    { 24703, 24708, 24708, 9797, 1, 1, { 24346, 24390, 0, 24434, 24479, 24523, 24568, 24613, 24658 } },
    { 24703, 24718, 24718, 24728, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24703, 24733, 24733, 24739, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24703, 24765, 24765, 24771, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24703, 24777, 24777, 24728, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24784, 866, 866, 24791, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24784, 24879, 24879, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24784, 2657, 2657, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 24784, 25276, 25276, 25281, 0, -1, { 24893, 24935, 24977, 25019, 25062, 25104, 25147, 25190, 25233 } },
    { 24784, 25338, 25338, 8732, 1, 1, { 0, 0, 0, 0, 0, 0, 2783, 0, 0 } },
    { 24784, 25679, 25679, 25686, 1, 2, { 25346, 25387, 0, 25428, 25470, 25511, 25553, 25595, 25637 } },
    { 24784, 25711, 25711, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 2828, 25922, 25922, 11671, 1, 1, { 25719, 25759, 0, 0, 0, 0, 25799, 25840, 25881 } },
    { 2828, 25928, 25928, 24316, 1, 2, { 0, 0, 0, 0, 0, 0, 2783, 0, 0 } },
    { 25938, 24733, 24733, 25942, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25938, 25955, 25955, 25959, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 25989, 25989, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 8737, 8737, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 16664, 16664, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 7563, 7563, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 16673, 16673, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 26348, 26348, 26355, 1, 1, { 26001, 26050, 26099, 0, 0, 26148, 26198, 26248, 26298 } },
    { 13390, 17511, 17511, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 17747, 17747, 26361, 1, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 26383, 26383, 26390, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 13386, 13386, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 23959, 23959, 26397, 0, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 13390, 26402, 26402, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 26409, 26409, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 13390, 26417, 26417, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26422, 3576, 3576, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26422, 5090, 5090, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26422, 5575, 5575, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 7231, 7231, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 26755, 26755, 7902, 1, 1, { 26430, 26470, 0, 26510, 26551, 26591, 26632, 26673, 26714 } },
    { 26427, 27070, 27070, 27074, 1, 2, { 26761, 26799, 0, 26837, 26876, 26914, 26953, 26992, 27031 } },
    { 26427, 7563, 7563, 27096, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 27104, 27104, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 27406, 27406, 27414, 0, 1, { 27108, 27150, 0, 27192, 27235, 27277, 27320, 27363, 0 } },
    { 26427, 27756, 27756, 7902, 1, 1, { 27423, 27464, 0, 27505, 27547, 27588, 27630, 27672, 27714 } },
    { 26427, 28096, 28096, 28103, 1, 2, { 27763, 27804, 0, 27845, 27887, 27928, 27970, 28012, 28054 } },
    { 26427, 28120, 28120, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 28452, 28452, 7902, 1, 1, { 28127, 28167, 0, 28207, 28248, 28288, 28329, 28370, 28411 } },
    { 26427, 28791, 28791, 7902, 1, 1, { 28458, 28499, 0, 28540, 28582, 28623, 28665, 28707, 28749 } },
    { 26427, 29147, 29147, 29156, 1, 2, { 28798, 28841, 0, 28884, 28928, 28971, 29015, 29059, 29103 } },
    { 26427, 29472, 29472, 24336, 0, 1, { 29171, 29208, 0, 29245, 29283, 29320, 29358, 29396, 29434 } },
    { 26427, 29800, 29800, 29806, 1, 2, { 29475, 29515, 0, 29555, 29596, 29636, 29677, 29718, 29759 } },
    { 26427, 7897, 7897, 27096, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 30174, 30174, 1275, 1, 1, { 29825, 29868, 0, 29911, 29955, 29998, 30042, 30086, 30130 } },
    { 26427, 30548, 30548, 1275, 1, 1, { 30183, 30228, 0, 30273, 30319, 30364, 30410, 30456, 30502 } },
    { 26427, 30908, 30908, 30917, 1, 2, { 30559, 30602, 0, 30645, 30689, 30732, 30776, 30820, 30864 } },
    { 26427, 30936, 30936, 27096, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 31268, 31268, 31274, 1, 2, { 30943, 30983, 0, 31023, 31064, 31104, 31145, 31186, 31227 } },
    { 26427, 31570, 31570, 31574, 1, 3, { 31290, 31336, 0, 0, 0, 31382, 31429, 31476, 31523 } },
    { 26427, 8231, 8231, 7902, 1, 1, { 31603, 31642, 0, 31681, 31721, 31760, 31800, 31840, 31880 } },
    { 26427, 31920, 31920, 31925, 0, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 26427, 31946, 31946, 31956, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 31983, 31990, 31990, 31998, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 31983, 32087, 32087, 32093, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32123, 32130, 32130, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32123, 32146, 32146, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32123, 32162, 32162, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32123, 32178, 32178, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 32123, 32194, 32194, 32201, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32123, 25955, 25955, 32262, 1, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32123, 8743, 8743, 32360, 1, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32796, 32802, 32802, 6446, 1, 1, { 32455, 32497, 0, 32539, 32582, 32624, 32667, 32710, 32753 } },
    { 32796, 33143, 33143, 6446, 1, 1, { 32810, 32851, 0, 32892, 32934, 32975, 33017, 33059, 33101 } },
    { 32796, 6097, 6097, 33150, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32796, 6430, 6430, 33150, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32796, 6440, 6440, 33150, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32796, 5471, 5471, 33150, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32796, 7112, 7112, 33165, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 32796, 7136, 7136, 33194, 3, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 25711, 873, 873, 33225, 1, -1, { 533, 574, 0, 615, 657, 698, 740, 782, 824 } },
    { 25711, 1231, 1231, 33225, 1, -1, { 922, 960, 0, 998, 1037, 1075, 1114, 1153, 1192 } },
    { 25711, 33640, 33640, 33645, 1, -1, { 33323, 33362, 0, 33401, 33441, 33480, 33520, 33560, 33600 } },
    { 25711, 1605, 1605, 33225, 1, -1, { 1280, 1320, 0, 1360, 1401, 1441, 1482, 1523, 1564 } },
    { 25711, 1928, 1928, 33225, 1, -1, { 1611, 1650, 0, 1689, 1729, 1768, 1808, 1848, 1888 } },
    { 25711, 2242, 2242, 33225, 1, -1, { 1933, 1971, 0, 2009, 2048, 2086, 2125, 2164, 2203 } },
    { 25711, 34040, 34040, 12193, 1, 1, { 33675, 33720, 0, 33765, 33811, 33856, 33902, 33948, 33994 } },
    { 34051, 34058, 34058, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 34398, 34398, 34403, 1, 1, { 34065, 34112, 34159, 0, 0, 34206, 34254, 34302, 34350 } },
    { 34051, 68, 68, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 31990, 31990, 34403, 1, 1, { 34411, 34461, 34511, 0, 0, 34561, 34612, 34663, 34714 } },
    { 34051, 35140, 35140, 34403, 1, 1, { 34765, 34818, 34871, 0, 0, 34924, 34978, 35032, 35086 } },
    { 34051, 35151, 35151, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35158, 35158, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35162, 35162, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35169, 35169, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35176, 35176, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35188, 35188, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35200, 35200, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35212, 35212, 35223, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35249, 35249, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35260, 35260, 35267, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35280, 35280, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35286, 35286, 35291, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 34051, 35310, 35310, 35291, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 34051, 2850, 2850, 35319, 1, 2, { 18138, 18180, 0, 18264, 18307, 18349, 0, 18392, 18471 } },
    { 34051, 35335, 35335, 35319, 1, 2, { 18138, 18180, 0, 18264, 18307, 18349, 0, 18392, 18471 } },
    { 34051, 35343, 35343, 35350, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35374, 35374, 35386, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35391, 35391, 35402, 3, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 34051, 35422, 35422, 35433, 1, 1, { 0, 0, 2921, 2970, 3020, 3069, 3119, 0, 0 } },
    { 34051, 35441, 35441, 35450, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 34051, 16261, 16261, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35462, 35462, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35470, 35470, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35479, 35479, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35489, 35489, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35497, 35497, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35507, 35507, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35521, 35521, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35528, 35528, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35541, 35541, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35556, 35556, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35571, 35571, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35582, 35582, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35594, 35594, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35605, 35605, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35622, 35622, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35638, 35638, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35651, 35651, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35662, 35662, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35674, 35674, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35686, 35686, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35698, 35698, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35710, 35710, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35728, 35728, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35747, 35747, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35765, 35765, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35782, 35782, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35789, 35789, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35803, 35803, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35816, 35816, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35824, 35824, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35833, 35833, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35843, 35843, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35855, 35855, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35864, 35864, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35876, 35876, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35886, 35886, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35901, 35901, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35916, 35916, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35924, 35924, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35934, 35934, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35942, 35942, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35953, 35953, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35962, 35962, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35977, 35977, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 35989, 35989, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36000, 36000, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36010, 36010, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36023, 36023, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36036, 36036, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36045, 36045, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36058, 36058, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36068, 36068, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36081, 36081, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36091, 36091, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36103, 36103, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36116, 36116, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36129, 36129, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36139, 36139, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36151, 36151, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36159, 36159, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36171, 36171, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36184, 36184, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36198, 36198, 0, 0, -1, { 495, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 36634, 36634, 36652, 1, 3, { 36210, 36270, 36330, 0, 0, 36390, 36451, 36512, 36573 } },
    { 35454, 37089, 37089, 37103, 1, 3, { 36693, 36749, 36805, 0, 0, 36861, 36918, 36975, 37032 } },
    { 35454, 37140, 37140, 37152, 2, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 37206, 37206, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 37224, 37224, 37232, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 37631, 37631, 34403, 1, 1, { 37242, 37290, 0, 37338, 37387, 37435, 37484, 37533, 37582 } },
    { 35454, 38034, 38034, 38048, 1, 1, { 37645, 37693, 0, 37741, 37790, 37838, 37887, 37936, 37985 } },
    { 35454, 38470, 38470, 38048, 1, 1, { 38057, 38108, 0, 38159, 38211, 38262, 38314, 38366, 38418 } },
    { 35454, 38487, 38487, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 38499, 38499, 38511, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 38928, 38928, 38943, 1, 1, { 38531, 38580, 0, 38629, 38679, 38728, 38778, 38828, 38878 } },
    { 35454, 39345, 39345, 39359, 1, 2, { 38956, 39004, 0, 39052, 39101, 39149, 39198, 39247, 39296 } },
    { 35454, 39389, 39389, 39403, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 35454, 39426, 39426, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 39445, 39445, 39451, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 35454, 39453, 39453, 39451, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 35454, 39459, 39459, 39474, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 35454, 39483, 39483, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 39893, 39893, 39908, 1, 1, { 39496, 39545, 0, 39594, 39644, 39693, 39743, 39793, 39843 } },
    { 35454, 40273, 40273, 40283, 1, 1, { 39916, 39960, 0, 40004, 40049, 40093, 40138, 40183, 40228 } },
    { 35454, 40293, 40293, 40303, 1, 1, { 18138, 18180, 0, 18264, 18307, 18349, 0, 18392, 18471 } },
    { 35454, 40313, 40313, 40323, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 40348, 40348, 40358, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 40383, 40383, 39451, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 35454, 40389, 40389, 39451, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 35454, 40395, 40395, 35433, 1, 1, { 0, 0, 2921, 2970, 3020, 3069, 3119, 0, 0 } },
    { 35454, 34051, 34051, 40413, 0, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 35454, 40446, 40446, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 40798, 31990, 31990, 40806, 1, 1, { 40457, 40499, 0, 40541, 40584, 40626, 40669, 40712, 40755 } },
    { 15923, 16275, 16275, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 40815, 40815, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 16286, 16286, 40824, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 15923, 16664, 16664, 7136, 1, 1, { 40844, 40887, 0, 40930, 40974, 41017, 41061, 41105, 41149 } },
    { 15923, 16673, 16673, 16679, 1, 3, { 41193, 41233, 0, 41273, 41314, 41354, 41395, 41436, 41477 } },
    { 15923, 41872, 41872, 17055, 0, 2, { 41518, 41568, 0, 41618, 41669, 41719, 41770, 41821, 0 } },
    { 15923, 17451, 17451, 42141, 1, 1, { 41879, 41922, 0, 0, 0, 41965, 42009, 42053, 42097 } },
    { 15923, 17485, 17485, 17496, 0, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 15923, 17506, 17506, 16679, 1, 3, { 42148, 42187, 0, 42226, 42266, 42305, 42345, 42385, 42425 } },
    { 15923, 6097, 6097, 42465, 1, 1, { 5748, 5790, 0, 5832, 5875, 5917, 5960, 6003, 6046 } },
    { 15923, 42472, 42472, 42479, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 42860, 42860, 12670, 1, 1, { 42488, 42534, 42580, 42626, 42673, 0, 42719, 42766, 42813 } },
    { 15923, 1231, 1231, 12149, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 10878, 10878, 12149, 0, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17511, 17511, 7136, 1, 1, { 40844, 40887, 0, 40930, 40974, 41017, 41061, 41105, 41149 } },
    { 15923, 17747, 17747, 16679, 1, 3, { 42871, 42911, 0, 42951, 42992, 43032, 43073, 43114, 43155 } },
    { 15923, 17753, 17753, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17761, 17761, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17769, 17769, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 43196, 43196, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17777, 17777, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 43206, 43206, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17785, 17785, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 43219, 43219, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 43229, 43229, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17793, 17793, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17801, 17801, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 17809, 17809, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 18115, 18115, 18120, 1, 1, { 43241, 43288, 43335, 0, 0, 43382, 43430, 43478, 43526 } },
    { 15923, 13386, 13386, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 18126, 18126, 40824, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 15923, 18132, 18132, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 18435, 18435, 18442, 0, 1, { 43574, 43615, 0, 43656, 43698, 43739, 43781, 43823, 0 } },
    { 15923, 18453, 18453, 18463, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 6440, 6440, 42465, 1, 1, { 6105, 6145, 0, 6185, 6226, 6266, 6307, 6348, 6389 } },
    { 15923, 18514, 18514, 18524, 1, 1, { 43865, 43886, 0, 43907, 43929, 43950, 43972, 43994, 44016 } },
    { 15923, 18528, 18528, 18541, 1, 1, { 44038, 44085, 0, 44132, 44180, 44227, 44275, 44323, 44371 } },
    { 15923, 18543, 18543, 18541, 1, 1, { 44419, 44466, 0, 44513, 44561, 44608, 44656, 44704, 44752 } },
    { 15923, 18556, 18556, 44800, 2, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 18581, 18581, 16679, 1, 3, { 44819, 44859, 0, 44899, 44940, 44980, 45021, 45062, 45103 } },
    { 15923, 18587, 18587, 16679, 1, 3, { 45144, 45185, 0, 45226, 45268, 45309, 45351, 45393, 45435 } },
    { 15923, 18594, 18594, 40824, 1, 2, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 15923, 18600, 18600, 18524, 1, 1, { 43865, 43886, 0, 43907, 43929, 43950, 43972, 43994, 44016 } },
    { 15923, 18611, 18611, 18618, 0, 2, { 45477, 45506, 0, 45535, 45565, 45594, 45624, 45654, 0 } },
    { 15923, 18639, 18639, 18442, 0, 1, { 45684, 45725, 0, 45766, 45808, 45849, 45891, 45933, 0 } },
    { 15923, 7112, 7112, 18618, 0, 2, { 45477, 45506, 0, 45535, 45565, 45594, 45624, 45654, 0 } },
    { 15923, 18646, 18646, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 19047, 19047, 46249, 1, 1, { 45975, 46020, 0, 0, 0, 46065, 46111, 46157, 46203 } },
    { 15923, 19084, 19084, 18442, 0, 1, { 46257, 46297, 0, 46337, 46378, 46418, 46459, 46500, 0 } },
    { 15923, 7136, 7136, 46541, 2, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 19090, 19090, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 19099, 19099, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 19105, 19105, 46918, 1, 1, { 46554, 46599, 46644, 46689, 46735, 0, 46780, 46826, 46872 } },
    { 15923, 19134, 19134, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 15923, 19140, 19140, 19146, 1, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 47306, 47310, 47310, 1275, 1, 1, { 46925, 46972, 0, 47019, 47067, 47114, 47162, 47210, 47258 } },
    { 47306, 47353, 47353, 0, 0, -1, { 0, 0, 0, 47323, 0, 0, 0, 0, 0 } },
    { 47306, 47358, 47358, 0, 0, -1, { 0, 0, 1246, 0, 0, 0, 0, 0, 0 } },
    { 47306, 47369, 47369, 47374, 0, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 0 } },
    { 47306, 47384, 47384, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47306, 47393, 47393, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47306, 47400, 47400, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47306, 47406, 47406, 0, 0, -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47413, 47424, 47424, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47413, 8236, 8236, 47430, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47413, 47445, 8236, 9797, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47453, 47463, 47463, 47467, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47453, 7907, 7907, 47473, 0, 1, { 0, 2872, 2921, 2970, 3020, 3069, 3119, 0, 3169 } },
    { 47453, 7917, 7917, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47486, 47424, 47424, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47486, 8236, 8236, 47430, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 47486, 47445, 8236, 9797, 1, 2, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16257, 16664, 16664, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16257, 16673, 16673, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16257, 17511, 17511, 25996, 1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16257, 17747, 17747, 26361, 1, 3, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 16257, 13386, 13386, 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
};
