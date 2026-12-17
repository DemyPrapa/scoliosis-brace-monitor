clc;
clear;
close all;

% Ορίστε το σωστό COM port και baud rate
serialPort = "COM6";  
baudRate = 115200;

% Προσπάθεια σύνδεσης με το Teensy
try
    s = serialport(serialPort, baudRate);
    disp("Επιτυχής σύνδεση με Teensy!");
catch
    error("Αποτυχία σύνδεσης! Βεβαιώσου ότι το Teensy είναι συνδεδεμένο σωστά.");
end

% Ρύθμιση γραφήματος
figure;
hold on;
grid on;
xlabel('Χρόνος (s)');
ylabel('Τιμές');
title('Μετρήσεις Θερμοκρασίας, Πίεσης FSR και Τάσης Μπαταρίας');

temperatureData = [];
pressureData = [];
powerData = [];
batteryData = [];
timeData = [];
startTime = tic;

while true
    if s.NumBytesAvailable > 0
        % Διαβάζουμε τη γραμμή δεδομένων από το Teensy
        rawData = readline(s);
        
        % Εκτυπώνουμε τα δεδομένα για να δούμε τι λαμβάνουμε
        disp(['Λήψη δεδομένων: ', rawData]);

        % Προσπαθούμε να αναλύσουμε τα δεδομένα με πιο ευέλικτο τρόπο
        % Αναζητούμε τα δεδομένα μετά από τα κλειδιά (FSR Voltage:, Power:, Temperature:, Battery Voltage:)
        fsrVoltage = regexp(rawData, 'FSR Voltage: ([\d\.]+)', 'tokens');
        power = regexp(rawData, 'Power: ([\d\.]+)', 'tokens');
        temperature = regexp(rawData, 'Temperature: ([\d\.]+)', 'tokens');
        batteryVoltage = regexp(rawData, 'Battery Voltage: ([\d\.]+)', 'tokens');

        % Αν βρεθούν όλες οι τιμές, τις αποθηκεύουμε
        if ~isempty(fsrVoltage) && ~isempty(power) && ~isempty(temperature) && ~isempty(batteryVoltage)
            % Μετατρέπουμε τα δεδομένα από cell σε αριθμούς
            fsrVoltage = str2double(fsrVoltage{1});
            power = str2double(power{1});
            temperature = str2double(temperature{1});
            batteryVoltage = str2double(batteryVoltage{1});
            
            % Υπολογισμός χρόνου
            elapsedTime = toc(startTime);  % Υπολογισμός χρόνου

            % Αποθήκευση δεδομένων
            pressureData = [pressureData, fsrVoltage];
            powerData = [powerData, power];
            temperatureData = [temperatureData, temperature];
            batteryData = [batteryData, batteryVoltage];
            timeData = [timeData, elapsedTime];

            % Σχεδίαση γραφήματος
            subplot(4,1,1);
            plot(timeData, temperatureData, 'r-', 'LineWidth', 2);
            title('Θερμοκρασία');
            xlabel('Χρόνος (s)');
            ylabel('Θερμοκρασία (°C)');
            grid on;

            subplot(4,1,2);
            plot(timeData, pressureData, 'g-', 'LineWidth', 2);
            title('Πίεση FSR');
            xlabel('Χρόνος (s)');
            ylabel('Πίεση (V)');
            grid on;

            subplot(4,1,3);
            plot(timeData, powerData, 'b-', 'LineWidth', 2);
            title('Ισχύς FSR');
            xlabel('Χρόνος (s)');
            ylabel('Ισχύς (W)');
            grid on;

            subplot(4,1,4);
            plot(timeData, batteryData, 'm-', 'LineWidth', 2);
            title('Τάση Μπαταρίας');
            xlabel('Χρόνος (s)');
            ylabel('Τάση (V)');
            grid on;

            drawnow;  % Ενημέρωση του γραφήματος
        else
            disp("Μη έγκυρη τιμή, παράλειψη... Δεδομένα: " + rawData);
        end
    end
end
