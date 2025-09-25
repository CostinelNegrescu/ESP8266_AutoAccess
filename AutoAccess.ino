#include <Arduino.h>
#include <ESP8266WiFi.h>

#define FIREBASE_USE_SD_CARD 0
#include <Firebase_ESP_Client.h> // By Mobizt

// ---------- CONFIG WIFI ----------
#define WIFI_SSID      "CasaNegrescuMesh"
#define WIFI_PASSWORD  "InternetGratis2024"

// ---------- CONFIG FIREBASE -------
#define API_KEY        "AIzaSyCM-rlpPSti4oAYsOzL-xASGno4guKMtS4"    // Web API Key din Firebase
#define FIREBASE_PROJECT_ID "smarthomenc-cce26"     // Project ID din Firebase
#define USER_EMAIL     "costinel.negrescu@gmail.com"     // Email autentificare
#define USER_PASSWORD  "12345678"               // Parola
#define DATABASE_URL "https://smarthomenc-cce26-default-rtdb.europe-west1.firebasedatabase.app"

FirebaseData stream;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
int streamInitialized = 0;
#define AUTO_ACCESS_STATUS_UNDEFINED (0)
#define AUTO_ACCESS_STATUS_CLOSED (1)
#define AUTO_ACCESS_STATUS_OPENED (2)
#define AUTO_ACCESS_STATUS_MOVING (3)

#define AUTO_ACCESS_CMD_UNDEFINED (0)
#define AUTO_ACCESS_CMD_CLOSE (1)
#define AUTO_ACCESS_CMD_OPEN (2)

#define OK (0)
#define N_OK (1)
int AutoAccess_State = AUTO_ACCESS_STATUS_UNDEFINED;

void setup()
{
    Serial.begin(9600);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Conectare la WiFi");

    // Conectare WiFi cu if/else
    while (WiFi.status() != WL_CONNECTED)
    {
        Serial.print(".");
        delay(300);
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("\nWiFi conectat!");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println("\nEroare: Nu m-am putut conecta la WiFi!");
    }

    //Config Firebase
    config.api_key = API_KEY;
    config.database_url = DATABASE_URL;
    auth.user.email = USER_EMAIL;
    auth.user.password = USER_PASSWORD;

    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    if (getAutoAccessFromServer() == OK)
    {
        switch(AutoAccess_State)
        {
        case AUTO_ACCESS_STATUS_UNDEFINED: 
            Serial.printf("AutoAccess status retrived from server %s\n","AUTO_ACCESS_STATUS_UNDEFINED");
            break;
        case AUTO_ACCESS_STATUS_CLOSED: 
            Serial.printf("AutoAccess status retrived from server %s\n","AUTO_ACCESS_STATUS_CLOSED");
            break;
        case AUTO_ACCESS_STATUS_OPENED: 
            Serial.printf("AutoAccess status retrived from server %s\n","AUTO_ACCESS_STATUS_OPENED");
            break;
        case AUTO_ACCESS_STATUS_MOVING: 
            Serial.printf("AutoAccess status retrived from server %s\n","AUTO_ACCESS_STATUS_MOVING");
            break;
        }  
    }
    else
    {
        Serial.printf("STARTUP_ERROR: at reading AutoAccess_State from server");
    }

    // Pornește streaming pe nodul /AutoAccess_Cmd
    if (!Firebase.RTDB.beginStream(&stream, "/AutoAccess_Cmd")) 
    {
        Serial.printf("Eroare start stream: %s\n", stream.errorReason().c_str());
    } 
    else 
    {
        Serial.println("Stream pornit cu succes");
        Firebase.RTDB.setStreamCallback(&stream, streamCallback, streamTimeoutCallback);
    }

}

// callback-ul care se cheamă automat când valoarea se schimbă
void streamCallback(FirebaseStream data)
{
    if (streamInitialized == 1)
    {
        Serial.printf("Schimbare pe: %s\n", data.streamPath().c_str());

        if (data.dataTypeEnum() == fb_esp_rtdb_data_type_integer)
        {
            int cmd = data.intData();
        

            // aici pui logica ta (ex: controlează releu, LED etc.)
            if (cmd == AUTO_ACCESS_CMD_CLOSE)
            {
                Serial.printf("AutoAccess CMD received: %s\n","AUTO_ACCESS_STATUS_CLOSED");
            }
            if (cmd == AUTO_ACCESS_CMD_OPEN)
            {
                Serial.printf("AutoAccess CMD received: %s\n","AUTO_ACCESS_CMD_OPEN");
            }
        }
    }
    else
    {
        streamInitialized = 1;
    }
   
}

// callback pentru erori de conexiune
void streamTimeoutCallback(bool timeout)
{
    if (timeout)
    {
        Serial.println("Stream timeout, reconectare...");
    }
}

int getAutoAccessFromServer()
{
    int retCode = N_OK;
    if (Firebase.RTDB.getInt(&fbdo, "/AutoAccessState")) 
    {
        // Succes
        AutoAccess_State = fbdo.intData();
        retCode = OK;
    } 
    else 
    {
        // Eroare
        Serial.print("Eroare: ");
        Serial.println(fbdo.errorReason());
        retCode = N_OK;
    }
  return retCode;
}

int setAutoAccessFromServer()
{
    int retCode = N_OK;
    if(Firebase.RTDB.setInt(&fbdo, "/AutoAccessState", AutoAccess_State))
    {
        retCode = OK;
    }
    else
    {
        Serial.print("Eroare la scriere: ");
        Serial.println(fbdo.errorReason());
        retCode = N_OK;
    }
   
  return retCode;
}

void loop()
{
if (Serial.available() > 0) {
    char comanda = Serial.read();  // citește un caracter

    if (comanda == 'a') {
      Serial.println("poarta inchisa");
      AutoAccess_State = AUTO_ACCESS_STATUS_CLOSED;
      setAutoAccessFromServer();
    }
    else if (comanda == 'b') {
      Serial.println("poarta deschisa");
      AutoAccess_State = AUTO_ACCESS_STATUS_OPENED;
      setAutoAccessFromServer();
    }
    else if (comanda == 'c') {
      Serial.println("poarta deschisa");
      AutoAccess_State = AUTO_ACCESS_STATUS_MOVING;
      setAutoAccessFromServer();
    }

  }
}