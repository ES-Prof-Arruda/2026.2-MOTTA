static const char pagina_opg[] = R"rawliteral(<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#1d5c8f">
<title>Contador de OPG</title>
<style>
:root {
  --vidro: #eaf1f3;
  --tinta: #14262e;
  --apagado: #5d727b;
  --linha: #cddbe0;
  --azul: #1d5c8f;
  --azul-escuro: #154670;
  --iodo: #8a4f08;
  --iodo-fundo: #fbefd9;
  --verde: #1d6b45;  --verde-fundo: #e2f2e9;
  --vermelho: #9c2b2b; --vermelho-fundo: #f8e3e3;
}
* { box-sizing: border-box; }
body { margin: 0; background: var(--vidro); color: var(--tinta); font: 16px/1.45 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }
main { max-width: 520px; margin: 0 auto; padding: 14px 14px 32px; }

header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; }
h1 { font-size: 19px; font-weight: 700; margin: 0; letter-spacing: -0.01em; }
.estado { display: flex; align-items: center; gap: 7px; font-size: 14px; color: var(--apagado); }
.estado::before { content: ""; width: 9px; height: 9px; border-radius: 50%; background: #b9c7cc; }
.estado.ligado::before { background: #1f9d63; }
.estado.erro::before { background: #c0392b; }

.visor { position: relative; aspect-ratio: 4 / 3; background: #0d171c; border-radius: 6px; overflow: hidden; }
.visor img { display: block; width: 100%; height: 100%; object-fit: contain; }
.visor i { position: absolute; width: 22px; height: 22px; border: 0 solid rgba(255, 255, 255, 0.9); pointer-events: none; }
.visor i:nth-of-type(1) { top: 10px; left: 10px; border-top-width: 3px; border-left-width: 3px; }
.visor i:nth-of-type(2) { top: 10px; right: 10px; border-top-width: 3px; border-right-width: 3px; }
.visor i:nth-of-type(3) { bottom: 10px; left: 10px; border-bottom-width: 3px; border-left-width: 3px; }
.visor i:nth-of-type(4) { bottom: 10px; right: 10px; border-bottom-width: 3px; border-right-width: 3px; }
.flash { position: absolute; inset: 0; background: #fff; opacity: 0; pointer-events: none; }
.flash.pisca { animation: pisca 0.25s ease-out; }
@keyframes pisca { from { opacity: 0.85; } to { opacity: 0; } }

.disparo { display: flex; flex-direction: column; align-items: center; margin: 18px 0 6px; }
#registrar { width: 76px; height: 76px; border-radius: 50%; border: 0; background: var(--azul); box-shadow: 0 0 0 4px var(--vidro), 0 0 0 7px var(--azul); cursor: pointer; transition: transform 0.1s; }
#registrar:active { transform: scale(0.94); }
#registrar:disabled { background: #8fb0c9; box-shadow: 0 0 0 4px var(--vidro), 0 0 0 7px #8fb0c9; cursor: default; }
#registrar:focus-visible, a.botao:focus-visible { outline: 3px solid var(--tinta); outline-offset: 6px; }
.disparo label { margin-top: 14px; font-size: 15px; font-weight: 600; }
.dica { margin: 4px 0 0; font-size: 14px; color: var(--apagado); text-align: center; }

#painel { margin-top: 22px; background: #fff; border: 1px solid var(--linha); border-radius: 6px; padding: 12px; }
#painel[hidden] { display: none; }
#painel h2 { font-size: 16px; margin: 0 0 10px; }
.linha { display: flex; gap: 14px; }
.linha img { width: 46%; aspect-ratio: 4 / 3; object-fit: cover; border-radius: 4px; background: #0d171c; }
dl { margin: 0; flex: 1; display: grid; grid-template-columns: 1fr; gap: 6px; align-content: start; }
dt { font-size: 13px; color: var(--apagado); }
dd { margin: 0; font-size: 26px; font-weight: 700; line-height: 1.1; font-variant-numeric: tabular-nums; }
.situacao { display: inline-block; margin-top: 12px; padding: 4px 10px; border-radius: 12px; font-size: 14px; font-weight: 600; background: var(--iodo-fundo); color: var(--iodo); }
.situacao.baixo { background: var(--verde-fundo); color: var(--verde); }
.situacao.alto { background: var(--vermelho-fundo); color: var(--vermelho); }
#explica { margin: 8px 0 0; font-size: 14px; color: var(--apagado); }
a.botao { display: inline-block; margin-top: 12px; padding: 10px 14px; border-radius: 4px; background: var(--azul); color: #fff; font-size: 15px; font-weight: 600; text-decoration: none; }
a.botao:active { background: var(--azul-escuro); }

@media (prefers-reduced-motion: reduce) { .flash.pisca { animation: none; } #registrar { transition: none; } }
</style>
</head>
<body>
<main>

<header>
  <h1>Contador de OPG</h1>
  <div class="estado" id="estado" role="status">Conectando...</div>
</header>

<div class="visor">
  <img id="video" alt="Vídeo ao vivo da câmera">
  <i></i><i></i><i></i><i></i>
  <div class="flash" id="flash"></div>
</div>

<div class="disparo">
  <button id="registrar" onclick="registrar()" aria-label="Registrar foto"></button>
  <label for="registrar" id="rotulo">Registrar foto</label>
  <p class="dica" id="dica">Ajuste o foco e registre a foto.</p>
</div>

<section id="painel" hidden>
  <h2>Última foto</h2>
  <div class="linha">
    <img id="foto" alt="Última foto registrada">
    <dl>
      <dt>Ovos prováveis</dt><dd id="rOvos">-</dd>
      <dt>OPG</dt><dd id="rOpg">-</dd>
    </dl>
  </div>
  <span class="situacao" id="situacao">Aguardando análise</span>
  <p id="explica">A contagem de ovos aparece aqui quando a análise automática estiver instalada.</p>
  <a class="botao" id="baixar" href="#" download="foto.jpg">Baixar foto</a>
</section>

</main>

<script>
var RES_VIDEO = 6;
var RES_FOTO = 10;
var FATOR = 100;

var video = document.getElementById("video");
var estado = document.getElementById("estado");
var registrando = false;
var urlFoto = null;

function mostrarEstado(texto, classe) {
  estado.innerHTML = texto;
  estado.className = "estado " + (classe || "");
}

function urlVideo() {
  var porta = Number(location.port || 80) + 1;
  return location.protocol + "//" + location.hostname + ":" + porta + "/stream?t=" + Date.now();
}

function ligarVideo() {
  mostrarEstado("Conectando...", "");
  video.src = urlVideo();
  setTimeout(conferirVideo, 3000);
}

function conferirVideo() {
  if (!registrando && video.naturalWidth > 0) {
    mostrarEstado("Ao vivo", "ligado");
  }
}

video.onload = function () {
  mostrarEstado("Ao vivo", "ligado");
};

video.onerror = function () {
  if (registrando) {
    return;
  }
  mostrarEstado("Sem imagem. Reconectando...", "erro");
  setTimeout(ligarVideo, 2000);
};

function esperar(ms) {
  return new Promise(function (resolve) { setTimeout(resolve, ms); });
}

function comando(nome, valor) {
  return fetch("/control?var=" + nome + "&val=" + valor);
}

function pegarFoto() {
  return fetch("/capture?t=" + Date.now()).then(function (r) {
    if (!r.ok) {
      throw new Error("falha na foto");
    }
    return r.blob();
  });
}

async function registrar() {
  var botao = document.getElementById("registrar");
  var rotulo = document.getElementById("rotulo");
  registrando = true;
  botao.disabled = true;
  rotulo.innerHTML = "Registrando...";
  window.stop();

  try {
    rotulo.innerHTML = "Analisando...";
    var analise = null;
    try {
      analise = await contar();
    } catch (erro2) {
      analise = { erro: "a análise não respondeu" };
    }

    rotulo.innerHTML = "Registrando...";
    await comando("framesize", RES_FOTO);
    await esperar(1200);
    await pegarFoto();
    await pegarFoto();
    await pegarFoto();
    var foto = await pegarFoto();
    mostrarFoto(foto, analise);
  } catch (erro) {
    document.getElementById("dica").innerHTML = "Não foi possível registrar a foto. Tente de novo.";
  }

  try {
    await comando("framesize", RES_VIDEO);
  } catch (erro) {
  }
  registrando = false;
  ligarVideo();
  botao.disabled = false;
  rotulo.innerHTML = "Registrar foto";
}

function dois(x) {
  return (x < 10 ? "0" : "") + x;
}

function mostrarFoto(foto, analise) {
  if (urlFoto) {
    URL.revokeObjectURL(urlFoto);
  }
  urlFoto = URL.createObjectURL(foto);

  var d = new Date();
  var nome = "foto_" + d.getFullYear() + dois(d.getMonth() + 1) + dois(d.getDate()) + "_" +
             dois(d.getHours()) + dois(d.getMinutes()) + dois(d.getSeconds()) + ".jpg";

  document.getElementById("foto").src = urlFoto;
  var baixar = document.getElementById("baixar");
  baixar.href = urlFoto;
  baixar.download = nome;
  document.getElementById("painel").hidden = false;
  document.getElementById("dica").innerHTML = "Foto registrada. Ajuste o foco para registrar outra.";

  var flash = document.getElementById("flash");
  flash.classList.remove("pisca");
  void flash.offsetWidth;
  flash.classList.add("pisca");

  if (analise && typeof analise.erro === "number" && analise.erro === 0) {
    mostrarResultado(analise.ovos, analise.candidatos, analise.notas, analise.ms);
  } else {
    mostrarFalha(analise);
  }
}

function contar() {
  var modelo = location.search.indexOf("m=B") >= 0 ? "B" : "A";
  return fetch("/contar?m=" + modelo).then(function (r) { return r.json(); });
}

function mostrarFalha(analise) {
  var motivo = "A análise não respondeu.";
  if (analise && typeof analise.erro === "string") {
    motivo = analise.erro.charAt(0).toUpperCase() + analise.erro.slice(1) + ".";
  } else if (analise && analise.erro === 1) {
    motivo = "A placa ficou sem memória (confira se ela tem PSRAM).";
  } else if (analise && analise.erro === 2) {
    motivo = "A análise ficou incompleta (imagem complicada demais).";
  }
  document.getElementById("rOvos").innerHTML = "-";
  document.getElementById("rOpg").innerHTML = "-";
  var s = document.getElementById("situacao");
  s.innerHTML = "Sem análise";
  s.className = "situacao";
  document.getElementById("explica").innerHTML = motivo + " A foto foi registrada: baixe e tente de novo.";
}

function mostrarResultado(ovos, candidatos, notas, ms) {
  var opg = ovos * FATOR;
  var classe = "Baixo";
  var aviso = "Não tratar; monitorar.";
  var cor = "baixo";

  if (opg > 600) {
    classe = "Alto";
    aviso = "Tratar; se houver sinais clínicos graves, avaliação veterinária.";
    cor = "alto";
  } else if (opg >= 200) {
    classe = "Intermediário";
    aviso = "Decidir pela condição do animal: tratar se houver sinais; senão, monitorar.";
    cor = "";
  }

  document.getElementById("rOvos").innerHTML = ovos;
  document.getElementById("rOpg").innerHTML = opg;
  var s = document.getElementById("situacao");
  s.innerHTML = classe;
  s.className = "situacao " + cor;
  var detalhe = candidatos + (candidatos == 1 ? " objeto analisado" : " objetos analisados");
  if (notas && notas.length) {
    detalhe = detalhe + " (notas de 0 a 100: " + notas.join(", ") + ")";
  }
  document.getElementById("explica").innerHTML = aviso + " " + detalhe + ", em " + (ms / 1000).toFixed(1) + " s.";
}

window.onbeforeunload = function () {
  if (urlFoto) {
    return "A foto registrada será perdida.";
  }
};

comando("framesize", RES_VIDEO).then(ligarVideo).catch(ligarVideo);
</script>

</body>
</html>
)rawliteral";
