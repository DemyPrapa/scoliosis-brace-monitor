# Companion app

Android app (`BluetoothSensorApp`) built with MIT App Inventor. It connects to the HC-05 module and:

- shows live force readings from the three sensors, as numbers and as a chart
- sets the daily wear goal
- sets the device clock
- shows the daily wear time and whether the goal was met
- warns when the SD card is not recording

## Code

App Inventor apps are written with visual blocks instead of text. This is the complete code of the app. Click the image to see it in full size.

[![App Inventor blocks](blocks.png)](blocks.png)

| Block | What it does |
|---|---|
| `Screen1.Initialize` | Hides the three sections until a button is pressed |
| `ListPicker1` | Lists the paired Bluetooth devices and connects to the selected one |
| `BT_Clock.Timer` | Reads the messages from the Teensy, updates the labels and adds the forces to the chart |
| `Button2.Click` | Sends the daily goal, for example `SETGOAL:15:00` |
| `TimeRefresh.Click` | Sends the phone's date and time with `SETTIME:` |
| `SnsorsResults`, `CellBattery`, `Goal` | Switch between the sensor, clock and goal sections |
