function resumen = comparar_filtros(captura)
% Compara exactamente los filtros de EMG_ADC_BUZZER_2 en MATLAB.
%   comparar_filtros                  % Señal sintética con SNR conocido.
%   comparar_filtros(captura)         % Ventana adquirida por monitor_emg.
% IIR: y[n] = .7*x[n] + .3*y[n-1];  FIR: y[n] = (x[n]+x[n-1])/2.
if nargin == 0
    fs = 2000;
    t = (0:4*fs-1)'/fs;
    rng(3407);
    limpia = 0.12*sin(2*pi*125*t) + 0.07*sin(2*pi*220*t) + 0.035*sin(2*pi*380*t);
    ruido = 0.06*sin(2*pi*850*t) + 0.04*sin(2*pi*60*t) + 0.025*randn(size(t));
    x = 1+limpia+ruido;
    yi = filter(0.7,[1 -0.3],x,0.3*x(1));
    yf = filter([0.5 0.5],1,x,0.5*x(1));
    valido = 201:numel(x);
    snr = @(s,r) 10*log10(sum(s(valido).^2)/sum(r(valido).^2));
    snrEntrada = repmat(snr(limpia,ruido),2,1);
    snrSalida = [snr(filter(0.7,[1 -0.3],limpia),filter(0.7,[1 -0.3],ruido)); ...
        snr(filter([0.5 0.5],1,limpia),filter([0.5 0.5],1,ruido))];
    errorRMS = [NaN;NaN];
    fuente = "Simulación con referencia conocida";
else
    assert(isstruct(captura) && isfield(captura,'adcV'),'Usar captura de monitor_emg.');
    fs = captura.fs;
    x = captura.adcV(:);
    t = (0:numel(x)-1)'/fs;
    % El estado previo de la ventana se reconstruye con la primera salida.
    yi = filter(0.7,[1 -0.3],x,captura.iirV(1)-0.7*x(1));
    yf = filter([0.5 0.5],1,x,captura.firV(1)-0.5*x(1));
    errorRMS = 1000*[sqrt(mean((yi-captura.iirV(:)).^2)); ...
        sqrt(mean((yf-captura.firV(:)).^2))];
    snrEntrada = [NaN;NaN]; snrSalida = [NaN;NaN];
    fuente = captura.fuente + " - ventana del monitor";
end

% Respuestas teóricas evaluadas directamente (sin toolbox adicional).
w = linspace(0,pi,4097)'; f = w*fs/(2*pi);
H = [0.7./(1-0.3*exp(-1j*w)), (1+exp(-1j*w))/2];
mag = 20*log10(max(abs(H),1e-12));
retardo = -[gradient(unwrap(angle(H(:,1))),w), ...
    gradient(unwrap(angle(H(:,2))),w)]*1000/fs;
retardo(end,2) = NaN;
A = -interp1(f,mag,[60 450 900]);
resumen = table(["IIR";"FIR media movil (2)"],[1;1],[1;1],[2;1], ...
    A(1,:)',A(2,:)',A(3,:)',interp1(f,retardo,100)', ...
    snrEntrada,snrSalida,errorRMS, ...
    'VariableNames',{'Filtro','Orden','Multiplicaciones','SumasRestas', ...
    'Atenuacion60_dB','Atenuacion450_dB','Atenuacion900_dB', ...
    'Retardo100_ms','SNR_entrada_dB','SNR_salida_dB','ErrorRMS_mV'});
disp(resumen)
if nargin == 1
    disp('SNR requiere una referencia limpia conocida. NaN indica que no está disponible.');
end

fig = figure('Name','UNP - comparación FIR vs IIR','WindowStyle','normal');
tiledlayout(fig,2,2,'TileSpacing','compact');
nexttile
plot(t*1000,[x yi yf]); grid on; xlim([0 min(t(end)*1000,120)]);
legend('ADC','IIR MATLAB','FIR MATLAB','Location','best');
xlabel('Tiempo (ms)'); ylabel('V'); title('Mismas muestras para ambos filtros');
nexttile
[fx,ax] = espectro([x yi yf],fs);
plot(fx,ax*1000); grid on; xlim([0 fs/2]);
legend('ADC','IIR','FIR','Location','best');
xlabel('Frecuencia (Hz)'); ylabel('mV pico'); title('FFT antes y después');
nexttile
plot(f,mag,'LineWidth',1.2); grid on; ylim([-60 2]);
legend('IIR','FIR','Location','best');
xlabel('Frecuencia (Hz)'); ylabel('dB'); title('Respuesta en magnitud');
nexttile
plot(f,retardo,'LineWidth',1.2); grid on; xlim([0 fs/2]);
legend('IIR','FIR','Location','best');
xlabel('Frecuencia (Hz)'); ylabel('ms'); title('Retardo de grupo');
sgtitle(fig,fuente)
end

function [f,a] = espectro(x,fs)
n = size(x,1);
w = 0.5-0.5*cos(2*pi*(0:n-1)'/(n-1));
a = abs(fft((x-mean(x,1)).*w))/sum(w);
a = a(1:floor(n/2)+1,:);
if mod(n,2)==0
    a(2:end-1,:) = 2*a(2:end-1,:);
else
    a(2:end,:) = 2*a(2:end,:);
end
f = (0:size(a,1)-1)'*fs/n;
end
