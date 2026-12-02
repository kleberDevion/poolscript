/* Cliente LSP mínimo: pergunta a versão do motor ao servidor instalado e pede
 * o diagnóstico do arquivo passado. É sonda de bancada, não vai pro projeto. */
const { spawn } = require("child_process");
const fs = require("fs");

const arq = process.argv[2];
const uri = "file://" + arq;
const texto = fs.readFileSync(arq, "utf8");
const raiz = "file://" + require("path").dirname(arq);

const p = spawn("/usr/local/bin/jinga-lsp", [], {
  stdio: ["pipe", "pipe", "pipe"],
});
let buf = Buffer.alloc(0);
const pend = new Map();
let id = 0;

function envia(obj) {
  const s = JSON.stringify(obj);
  p.stdin.write(`Content-Length: ${Buffer.byteLength(s)}\r\n\r\n${s}`);
}
function pede(method, params) {
  const meu = ++id;
  return new Promise((ok) => {
    pend.set(meu, ok);
    envia({ jsonrpc: "2.0", id: meu, method, params });
  });
}
p.stdout.on("data", (d) => {
  buf = Buffer.concat([buf, d]);
  for (;;) {
    const i = buf.indexOf("\r\n\r\n");
    if (i < 0) return;
    const m = /Content-Length: (\d+)/.exec(buf.slice(0, i).toString());
    const n = parseInt(m[1], 10);
    if (buf.length < i + 4 + n) return;
    const msg = JSON.parse(buf.slice(i + 4, i + 4 + n).toString());
    buf = buf.slice(i + 4 + n);
    if (msg.id && pend.has(msg.id)) {
      pend.get(msg.id)(msg);
      pend.delete(msg.id);
    } else if (msg.method === "textDocument/publishDiagnostics") {
      console.log(
        "DIAGNOSTICO",
        JSON.stringify(msg.params.diagnostics, null, 1),
      );
    }
  }
});
p.stderr.on("data", (d) => console.log("stderr:", d.toString().slice(0, 300)));

(async () => {
  const ini = await pede("initialize", {
    processId: process.pid,
    rootUri: raiz,
    capabilities: {},
    initializationOptions: {},
  });
  console.log(
    "serverInfo:",
    JSON.stringify(ini.result && ini.result.serverInfo),
  );
  envia({ jsonrpc: "2.0", method: "initialized", params: {} });
  envia({
    jsonrpc: "2.0",
    method: "textDocument/didOpen",
    params: {
      textDocument: { uri, languageId: "jinga", version: 1, text: texto },
    },
  });
  await new Promise((r) => setTimeout(r, 2500));
  p.kill();
  process.exit(0);
})();
