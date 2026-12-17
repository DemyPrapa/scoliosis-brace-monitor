% Ορισμός σειριακής σύνδεσης
port = "COM6";          
baud = 9600;
s = serialport(port, baud);

N = 200;               
forces = zeros(N,3);

% Προετοιμασία figure
figure;
tiledlayout(3,1);

ax1 = nexttile;
h1 = plot(ax1, nan, nan, 'r'); grid on; title('FSR 1 (N)');
ylabel('Force [N]');

ax2 = nexttile;
h2 = plot(ax2, nan, nan, 'b'); grid on; title('FSR 2 (N)');
ylabel('Force [N]');

ax3 = nexttile;
h3 = plot(ax3, nan, nan, 'g'); grid on; title('FSR 3 (N)');  
ylabel('Force [N]'); xlabel('Samples');

disp("Ξεκινά η λήψη δεδομένων...");
i = 0;
while i < N
    line = readline(s);       % Διάβασε μια γραμμή
    str = strtrim(line);      % Καθάρισε κενά
    
    % Έλεγξε αν η γραμμή περιέχει Force
    if contains(str,"Force1(N):")
        num = sscanf(str,"Force1(N): %f");
        i = i + 1;
        forces(i,1) = num;
        
    elseif contains(str,"Force2(N):")
        num = sscanf(str,"Force2(N): %f");
        forces(i,2) = num;
        
    elseif contains(str,"Force3(N):")
        num = sscanf(str,"Force3(N): %f");
        forces(i,3) = num;
        
        set(h1,'XData',1:i,'YData',forces(1:i,1));
        set(h2,'XData',1:i,'YData',forces(1:i,2));
        set(h3,'XData',1:i,'YData',forces(1:i,3));
        drawnow;
    end
end
