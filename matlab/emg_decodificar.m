function [captura, resto] = emg_decodificar(datos)
% Busca una trama EMG2 completa y valida el CRC antes de entregar los datos.
captura = [];
resto = uint8(datos(:).');
while true
    posiciones = strfind(char(resto), 'EMG2');
    if isempty(posiciones)
        resto = resto(max(1,numel(resto)-2):end);
        return
    end
    resto = resto(posiciones(1):end);
    if numel(resto) < 20, return, end

    fs = double(le(resto(13:14),'uint16'));
    n = double(le(resto(15:16),'uint16'));
    vref = double(le(resto(17:18),'uint16'));
    if fs ~= 2000 || n ~= 256 || vref < 2000 || vref > 3700
        resto = resto(2:end);
        continue
    end

    bins = n/2+1;
    longitud = 20+8*n+4*bins+2;
    if numel(resto) < longitud, return, end
    trama = resto(1:longitud);
    if crc16(trama(1:end-2)) ~= le(trama(end-1:end),'uint16')
        resto = resto(2:end);
        continue
    end

    escala = vref/1000/4095;
    valores = reshape(double(le(trama(21:20+8*n),'uint16')),4,n).' * escala;
    captura = struct('fuente',"STM32", ...
        'secuencia',double(le(trama(5:8),'uint32')), ...
        'indice',double(le(trama(9:12),'uint32')), ...
        'fs',fs,'N',n,'vref_mV',vref, ...
        'adcV',valores(:,1),'iirV',valores(:,2), ...
        'firV',valores(:,3),'envolventeV',valores(:,4), ...
        'fftV',double(le(trama(21+8*n:longitud-2),'uint32')).'/1e6);
    resto = resto(longitud+1:end);
    return
end
end

function valor = le(bytes,tipo)
valor = typecast(bytes,tipo);
[~,~,endian] = computer;
if endian == 'B', valor = swapbytes(valor); end
end

function crc = crc16(bytes)
persistent tabla
if isempty(tabla)
    tabla = zeros(256,1,'uint16');
    for k = 0:255
        v = bitshift(uint16(k),8);
        for j = 1:8
            alto = bitand(v,uint16(32768)) ~= 0;
            v = bitshift(v,1);
            if alto, v = bitxor(v,uint16(4129)); end
        end
        tabla(k+1) = v;
    end
end
crc = uint16(65535);
for b = bytes
    indice = bitxor(bitshift(crc,-8),uint16(b));
    crc = bitxor(bitshift(crc,8),tabla(double(indice)+1));
end
end
