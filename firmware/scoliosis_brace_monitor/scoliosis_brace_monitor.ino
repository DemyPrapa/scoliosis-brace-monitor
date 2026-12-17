#include <SD.h>
#include <SPI.h>
#include <Wire.h>
#include <RTClib.h>

#define SENSOR_AREA 0.000127  // m² (for FSR 0.5'' with approximately 1.27 cm² surface area)
#define READ_INTERVAL 1000    // π.χ. 100 ms
unsigned long lastRead = 0;

const int SD_CS_PIN= 10;  // Chip Select for SD card
File dataFile;  // File for save in SD card
RTC_DS3231 rtc; // battery model

//For SD, Connection-Disconnection
bool sdOk = false; //boolean variable for SD card, true-> records| false-> fails to register
unsigned long lastSdCheck = 0;
const unsigned long sdCheckInterval = 2000;

const int FSR1_PIN = A0; // force sensor to analog A0
const int FSR2_PIN = A1; // force sensor to analog A1
const int FSR3_PIN = A2; // force sensor to analog A2

// Pressure timing variables
unsigned long pressureStart= 0;
unsigned long totalPressureTime= 0;
bool pressureActive= false;
int cutoffHour= 0;             // save and reset time (hour)
int cutoffMinute= 0;           // save and reset time (minutes)
bool reportedToday= false;

//for goals of the day
int goalHours = 15;        //goal-> 15h
int goalMinutes = 0;     // for examble 
double deviationHours = 0.016667; // deviation from target


void setup()
 {
    analogReadResolution(12); //Teensy: 0–4095
    Serial.begin(9600);   // USB → Serial Monitor
    Serial1.begin(9600);     //38400 for AT-Mode
    pinMode(FSR1_PIN,INPUT);
    pinMode(FSR2_PIN,INPUT);
    pinMode(FSR3_PIN,INPUT);


    Serial.println("FSR , Bluetooth are ready!");


     if (!SD.begin(SD_CS_PIN)) 
      {
        Serial.println("SD card initialization failed!" );
        sdOk = false;
        lastSdCheck = millis();
      } 
      else {
        Serial.println("SD card is ready.");
        sdOk = true;
     }

    
      dataFile= SD.open("data4.txt", FILE_WRITE);
      if (dataFile) 
      {
         // Title for SD card
         dataFile.println("RESULTS:");
         dataFile.close();
      } else 
         {
           Serial.println("Failed to open file for writing!");
           Serial1.println("SD ERROR: Failed to open file!" );
           sdOk = false;
         }
    

       //For real-time date and hour
       Wire.begin();

        if (!rtc.begin()) 
        {
          Serial.println("RTC not found");
          while (1);
        }

   
        if (rtc.lostPower()) 
         {
            Serial.println("RTC lost power, setting time!" );
            dataFile=SD.open("data4.txt",FILE_WRITE);
           
           //save this and SD card
            if (dataFile)
             {
                dataFile.println("RTC lost power, setting time!");
                dataFile.close();
             } 
             else {
                Serial.println("Failed to open file to log RTC lost power!");
             }
            
             rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));  // Computer Time
        }

        
        //One Time for adjusting
        //rtc.adjust(DateTime(F(__DATE__), F(__TIME__))); 

 }
 

float readSmoothedFSR(int pin, int samples = 10, int delayMs = 5) 
{
  long sum=0;
  for (int i=0; i < samples; i++)
   {
    sum += analogRead(pin);
    delay(delayMs);
   }
  return float(sum)/samples;
}


void checkForBluetoothCommands() 
{
  if (Serial1.available()) 
  {
    String input = Serial1.readStringUntil('\n'); 

    input.trim(); 
    Serial.println(input);

    // skip anything before the command
    int start = input.indexOf("SET");
    if (start > 0) input = input.substring(start);

    if (input.startsWith("SETTIME:"))
     {
      String datetime = input.substring(8); // break "SETTIME:"

      int year   = datetime.substring(0, 4).toInt();
      int month  = datetime.substring(5, 7).toInt();
      int day    = datetime.substring(8, 10).toInt();
      int hour   = datetime.substring(11, 13).toInt();
      int minute = datetime.substring(14, 16).toInt();
      int second = datetime.substring(17, 19).toInt();

      // the app sends 12-hour time with AM/PM at the end
      bool pm = input.endsWith("PM") || input.endsWith("pm") || input.endsWith("μ.μ.");
      bool am = input.endsWith("AM") || input.endsWith("am") || input.endsWith("π.μ.");
      if (pm && hour < 12) hour += 12;
      if (am && hour == 12) hour = 0;

      rtc.adjust(DateTime(year, month, day, hour, minute, second));
      Serial.println("RTC updated from Bluetooth!");
      Serial1.println("RTC updated from Bluetooth!");

      dataFile = SD.open("data4.txt", FILE_WRITE);
     
       if (dataFile)
        {
            DateTime now=rtc.now();
            dataFile.print( now.timestamp( DateTime::TIMESTAMP_DATE));
            dataFile.print(" ");
            dataFile.print( now.timestamp(DateTime::TIMESTAMP_TIME));
            dataFile.print(" - ");
            dataFile.println("RTC updated from Bluetooth!");
            dataFile.close();
        } else 
          {
            Serial.println( "Failed to open file to log RTC update from Bluetooth!" );
          }
      
    }

    else if(input.startsWith("SETGOAL:"))
     {
      Serial.println("Detected SETGOAL command");

      int firstColon= input.indexOf(':');
      int secondColon= input.indexOf(':', firstColon + 1);

      if(firstColon != -1 && secondColon != -1)
       {
        String hStr= input.substring(firstColon + 1, secondColon);
        String mStr= input.substring(secondColon + 1);

        int h= hStr.toInt();
        int m= mStr.toInt();

        if(h >= 0 && m >= 0 && m < 60) 
        {
          goalHours = h;
          goalMinutes = m;

          Serial.print("Goal time updated: ");
          Serial.print(goalHours);
          Serial.print("h ");
          Serial.print(goalMinutes);
          Serial.println("m");

          Serial1.print("Goal updated: ");
          Serial1.print(goalHours);
          Serial1.print("h ");
          Serial1.print(goalMinutes);
          Serial1.println("m");

          // for SD
          dataFile = SD.open("data4.txt", FILE_WRITE);
          if (dataFile) {
            DateTime now = rtc.now();
            dataFile.print(now.timestamp(DateTime::TIMESTAMP_DATE));
            dataFile.print(" ");
            dataFile.print(now.timestamp(DateTime::TIMESTAMP_TIME));
            dataFile.print(" - Goal updated to: ");
            dataFile.print(goalHours);
            dataFile.print("h ");
            dataFile.print(goalMinutes);
            dataFile.println("m");
            dataFile.close();
          } else {
            Serial.println("Could not open data4.txt to log goal update.");
          }
        } else {
          Serial.println("Invalid time: " + hStr + ":" + mStr);
          Serial1.println("Invalid time:.");
        }
      } else {
        Serial.println("Incorrect command format SETGOAL.");
        Serial1.println("Incorrect command format.");
      }
    }
  }
}


void loop()
{
    //forward any AT-commands (if you ever enter AT-Mode) 
    if (Serial.available()) 
    {
      Serial1.write(Serial.read());
    }
    if (millis() - lastRead >= READ_INTERVAL) 
    {
      lastRead = millis();

      float raw1= readSmoothedFSR(FSR1_PIN);
      float voltage1= raw1 * (3.3 / 4095.0);

      float raw2= readSmoothedFSR(FSR2_PIN);
      float voltage2 = raw2 * (3.3 / 4095.0);

      float raw3= readSmoothedFSR(FSR3_PIN);
      float voltage3 = raw3 * (3.3 / 4095.0);

      float forceN1= (voltage1 >= 0.1) ? pow(voltage1/ 3.3, 2.5) * 100.0 : 0.0;
      float forceN2= (voltage2 >= 0.1) ? pow(voltage2/ 3.3, 2.5) * 100.0 : 0.0;
      float forceN3= (voltage3 >= 0.1) ? pow(voltage3/ 3.3, 2.5) * 100.0 : 0.0;

      float press1kPa= (forceN1 / SENSOR_AREA)/ 1000.0;
      float press2kPa= (forceN2 / SENSOR_AREA)/ 1000.0;
      float press3kPa= (forceN3 / SENSOR_AREA)/ 1000.0;
      
      bool allAboveThreshold = (forceN1 > 3.0 && forceN2 > 3.0 && forceN3 > 3.0);

        if (allAboveThreshold)
         {
            if (!pressureActive)
             {
                pressureStart = millis();
                pressureActive = true;
             }
        } else {
            if (pressureActive)
             {
                totalPressureTime += millis() - pressureStart;
                pressureActive = false;
             }
        }


      Serial.print("Force1(N): ");
      Serial.print(forceN1,1);

      Serial.print("  Pressure1(kPa): ");
      Serial.print(press1kPa,1);
      
      Serial.print("  Raw1: ");   
      Serial.print(raw1);

      Serial.print("  V1: ");    
      Serial.println(voltage1, 3);

      Serial.print("Force2(N): ");
      Serial.print(forceN2,1);

      Serial.print("  Pressure2(kPa): ");
      Serial.print(press2kPa,1);

      Serial.print("  Raw2: ");   
      Serial.print(raw2);

      Serial.print("  V2: ");    
      Serial.println(voltage2, 3);

      Serial.print("Force3(N): ");
      Serial.print(forceN3,1);

      Serial.print("  Pressure3(kPa): ");
      Serial.print(press3kPa,1);

      Serial.print("  Raw3: ");   
      Serial.print(raw3);

      Serial.print("  V3: ");    
      Serial.println(voltage3, 3);

      
     //For Bluetooth 
      Serial1.println();
      Serial1.print(forceN1, 1);
      Serial1.print("/");
      Serial1.print(forceN2, 1);
      Serial1.print("/");
      Serial1.print(forceN3, 1);
      Serial1.println();
    
     Serial.println("Opening file...");
 
    unsigned long now = millis();

     if (!sdOk && (now- lastSdCheck>sdCheckInterval)) 
       {
         Serial.println("Trying to re-init SD...");

         if (SD.begin(SD_CS_PIN))
         {
          Serial.println("SD re-init OK" );
          Serial1.println("SD OK");
          sdOk= true;
          
          DateTime now= rtc.now();
          File resumeFile= SD.open("data4.txt", FILE_WRITE);
           if(resumeFile) 
            {
              resumeFile.print(now.timestamp(DateTime::TIMESTAMP_DATE));
              resumeFile.print(" ");
              resumeFile.print(now.timestamp(DateTime::TIMESTAMP_TIME));
              resumeFile.println(" ========== RECORDING STARTED AGAIN ==========");
              resumeFile.close();
            }
        }else{
           Serial.println("Still no SD");
           Serial1.println("SD ERROR");
          }

        lastSdCheck= millis();
      }

    if (sdOk)
     {
        if (!SD.begin(SD_CS_PIN)) 
        {
            Serial.println("SD.begin() failed just before writing!");
            Serial1.println("SD ERROR");
            sdOk= false;
            lastSdCheck= millis();

        } else {
            
            dataFile= SD.open("data4.txt",FILE_WRITE);
        
            if (dataFile)
            {
              DateTime now = rtc.now();
              dataFile.println( );
              dataFile.print(now.timestamp(DateTime::TIMESTAMP_DATE));
              dataFile.print(" ");
              dataFile.println(now.timestamp(DateTime::TIMESTAMP_TIME));
              dataFile.println( );

              dataFile.print("Force1(N): ");
              dataFile.print(forceN1,1);
              dataFile.print("  Force2(N): ");
              dataFile.print(forceN2,1);
              dataFile.print("  Force3(N): ");
              dataFile.println(forceN3,1);
              
              dataFile.print("Pressure1(kPa): ");
              dataFile.print(press1kPa,1);
              dataFile.print("  Pressure2(kPa): ");
              dataFile.print(press2kPa,1);
              dataFile.print("  Pressure3(kPa): ");
              dataFile.println(press3kPa,1);
              dataFile.println();


              dataFile.close();
              Serial.println("Wrote & closed.");
              Serial1.print("OK SD");

            } else 
              {
              Serial.println("Failed to open file for writing! ");
              Serial1.println("SD ERROR");
              sdOk = false;
              lastSdCheck = millis(); 
              }
          }
      }      

    }

        //For real-time date and hour

      DateTime now= rtc.now();
      Serial.print(now.timestamp(DateTime::TIMESTAMP_DATE));
      Serial.print(" ");
      Serial.println(now.timestamp(DateTime::TIMESTAMP_TIME));
      dataFile.flush();

      checkForBluetoothCommands();

          if (now.hour()== cutoffHour && now.minute()==cutoffMinute && !reportedToday) 
          {
            if (pressureActive) 
            {
              totalPressureTime += millis()-pressureStart;
              pressureActive= false;
            }

          unsigned long totalSeconds= totalPressureTime/1000;
          unsigned int hours= totalSeconds/3600;
          unsigned int minutes= (totalSeconds%3600)/60;
          unsigned int seconds=totalSeconds%60;

          Serial.println("====== DAILY REPORT ======" );
          Serial.print("Total time under pressure: ");
          Serial.print(hours);
          Serial.print("h ");
          Serial.print(minutes);
          Serial.print("m ");
          Serial.print(seconds);
          Serial.println("s");
          //total time under pressure for Bluetooth
          Serial1.print("Total time is Ready");
          Serial1.print("Total time under pressure: ");
          Serial1.print(hours);
          Serial1.print("h ");
          Serial1.print(minutes);
          Serial1.print("m ");
          Serial1.print(seconds);
          Serial1.println("s");
          Serial1.println("*");

     
         // goal calculation
        unsigned long goalSeconds= (goalHours*3600UL) + (goalMinutes*60UL);
        long deltaSeconds=long(totalSeconds)-long(goalSeconds);      //can be negative

        if (totalSeconds >= goalSeconds) 
         {
          Serial.println("Επιτυχία! Πέτυχες ή ξεπέρασες τον στόχο!");
          Serial1.println("SUCCES");
         } 
          else if (abs(deltaSeconds) <= deviationHours * 3600) 
           {
             Serial.println("Είσαι πολύ κοντά στον στόχο! Μπορείς λίγο ακόμα!");
             Serial1.println("LITTLE MORE");
           } else {
               Serial.println("Προσπάθησε περισσότερο αύριο!");
               Serial1.println("NO");
               }

          // Save to SD
          if(sdOk && SD.begin(SD_CS_PIN)) 
          {
              dataFile = SD.open("data4.txt",FILE_WRITE);
              if(dataFile) 
              {
                  dataFile.println("====== DAILY REPORT ======" );
                  dataFile.print(now.timestamp(DateTime::TIMESTAMP_DATE));
                  dataFile.print(" ");
                  dataFile.println(now.timestamp(DateTime::TIMESTAMP_TIME));
                  dataFile.print("Total time under pressure: ");
                  dataFile.print(hours);
                  dataFile.print("h ");
                  dataFile.print(minutes);
                  dataFile.print("m ");
                  dataFile.print(seconds);
                  dataFile.println("s");
                  dataFile.println();
                  if (totalSeconds >= goalSeconds)
                   {
                      dataFile.println("✅ Επιτυχία! Πέτυχες ή ξεπέρασες τον στόχο!");
                   } else if (abs(deltaSeconds)<=deviationHours*3600) 
                      {
                         dataFile.println("⚠️ Είσαι πολύ κοντά στον στόχο! Μπορείς λίγο ακόμα!" );
                      } else 
                        {
                          dataFile.println("❌ Προσπάθησε περισσότερο αύριο!" );
                        }

                  dataFile.println();
                  dataFile.close();

              }
          }

          totalPressureTime= 0;
          reportedToday= true;
      }

        // Reset flag once we've passed the cutoff minute
      if (now.hour()!=cutoffHour ||now.minute()!=cutoffMinute)
       {
          reportedToday= false;
       }

      delay(1000);
}