function ultima = monitor_emg(puerto)
% Monitor de EMG_ADC_BUZZER_2, STM32G474RE. Requiere MATLAB R2020b o posterior.
% Ejemplos:
%   captura = monitor_emg("COM5");       % Cierra la figura para terminar.
%   captura = monitor_emg("simulacion"); % Demostración sin placa.
%   comparar_filtros(captura)
if nargin == 0
    puertos = serialportlist("available");
    if isempty(puertos), error('No hay puertos COM disponibles.'); end
    disp(puertos)
    if numel(puertos) == 1
        puerto = puertos(1);
    else
        puerto = input('Puerto virtual ST-LINK (ej. COM5): ','s');
    end
end
puerto = string(puerto);
ultima = [];

fig = figure('Name','UNP - EMG, señal y espectro','WindowStyle','normal');
layout = tiledlayout(fig,2,2,'TileSpacing','compact');
a(1) = nexttile(layout); l(1) = plot(a(1),nan,nan);
title(a(1),'ADC original'); ylabel(a(1),'V');
a(2) = nexttile(layout); l(2) = plot(a(2),nan,nan,'LineWidth',1.2);
hold(a(2),'on'); l(3) = plot(a(2),nan,nan,'LineWidth',1.2);
legend(a(2),{'IIR','FIR media móvil (2)'},'Location','best');
title(a(2),'Filtros en el STM32'); ylabel(a(2),'V');
a(3) = nexttile(layout); l(4) = plot(a(3),nan,nan,'LineWidth',1.2);
title(a(3),'Envolvente, media móvil de 100'); ylabel(a(3),'mV');
a(4) = nexttile(layout); l(5) = plot(a(4),nan,nan,'LineWidth',1.2);
title(a(4),'FFT calculada en el STM32'); ylabel(a(4),'mV pico');
xlabel(a(4),'Frecuencia (Hz)');
for k = 1:3, xlabel(a(k),'Tiempo dentro de la ventana (ms)'); end
for k = 1:4, grid(a(k),'on'); end
encabezado = sgtitle(fig,'Esperando datos');

if strcmpi(puerto,'simulacion')
    ultima = ejemplo();
    dibujar(ultima,l,a,encabezado);
    return
end

try
    enlace = serialport(puerto,115200,'Timeout',1);
catch exc
    close(fig);
    rethrow(exc)
end
limpieza = onCleanup(@() volverTerminal(enlace)); %#ok<NASGU>
flush(enlace);
write(enlace,uint8('2'),'uint8');
buffer = uint8([]);
ultimoPaquete = tic;
while isgraphics(fig)
    disponibles = enlace.NumBytesAvailable;
    if disponibles > 0
        bytes = read(enlace,disponibles,'uint8');
        buffer = [buffer uint8(bytes(:).')]; %#ok<AGROW>
        while true
            [captura,buffer] = emg_decodificar(buffer);
            if isempty(captura), break, end
            ultima = captura;
            ultimoPaquete = tic;
        end
        if ~isempty(ultima) && isgraphics(fig)
            dibujar(ultima,l,a,encabezado);
        end
    end
    if toc(ultimoPaquete) > 3
        write(enlace,uint8('2'),'uint8');
        if isgraphics(fig)
            encabezado.String = "Esperando una trama EMG2 válida en " + puerto;
        end
        ultimoPaquete = tic;
    end
    drawnow limitrate
    pause(0.015)
end
end

function dibujar(c,l,a,tituloGeneral)
t = (0:c.N-1)'/c.fs*1000;
f = (0:c.N/2)'*c.fs/c.N;
set(l(1),'XData',t,'YData',c.adcV);
set(l(2),'XData',t,'YData',c.iirV);
set(l(3),'XData',t,'YData',c.firV);
set(l(4),'XData',t,'YData',1000*c.envolventeV);
set(l(5),'XData',f,'YData',1000*c.fftV);
for k = 1:3, xlim(a(k),[0 t(end)]); end
xlim(a(4),[0 c.fs/2]);
[amp,k] = max(c.fftV);
title(a(4),sprintf('FFT: pico %.2f Hz, %.2f mV',f(k),amp*1000));
tituloGeneral.String = sprintf('%s | Fs = %d Hz | FFT = %d | muestra inicial %u', ...
    c.fuente,c.fs,c.N,c.indice);
end

function volverTerminal(enlace)
try
    write(enlace,uint8('1'),'uint8');
catch
    % Puede haberse desconectado el ST-LINK durante la adquisición.
end
end

function c = ejemplo()
fs = 2000; n = 256; vref = 3300;
t = (0:n-1)'/fs;
q = vref/1000/4095;
x = q*round((1+0.2*sin(2*pi*125*t)+0.04*sin(2*pi*60*t)+0.025*sin(2*pi*850*t))/q);
y = filter(0.7,[1 -0.3],x,0.3*x(1));
z = filter([0.5 0.5],1,x,0.5*x(1));
mag = q*round(abs(y-1)/q);
env = filter(ones(1,100),1,mag)./min((1:n)',100);
w = 0.5-0.5*cos(2*pi*(0:n-1)'/(n-1));
a = abs(fft((x-mean(x)).*w))/sum(w);
a = a(1:n/2+1); a(2:end-1) = 2*a(2:end-1); a(1) = 0;
c = struct('fuente',"SIMULACION",'secuencia',1,'indice',0,'fs',fs, ...
    'N',n,'vref_mV',vref,'adcV',x,'iirV',q*round(y/q), ...
    'firV',q*round(z/q),'envolventeV',q*round(env/q),'fftV',a);
end
