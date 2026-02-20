# BMW F10, F11, F12, and F13 steering column adjust motor [STM32L432KC]
The part number is [6787926](https://allegro.pl/listing?string=6787926). We are going to experiment with a speed control loop. The goal is to get familiar with limitations of pulse counting as a speed calculation method. A low-CPR (counts per revolution) sensor is used to explore limits of the closed-loop dynamics. Filtering is king, but measuring is queen - and the queen is always right. That is why we usually go for pulse timing when it comes to speed calculation. The steering column adjust motor is equipped with a single two-wire Hall effect sensor - no direction of rotation can be sensed. Spoiler: that is not going to stop us from reversing the drive.

![BMW steering column adjust motor in action](/Assets/Images/bmw_steering_column_adjust_motor_in_action.jpg)
![Speed control via pulse counting (serial plotter)](/Assets/Images/speed_calculation_pulse_counting_serial_plotter.JPG)

# Missing files?
Don't worry :slightly_smiling_face: Just log in to MyST and hit Alt-K to generate /Drivers/CMCIS/ and /Drivers/STM32L4xx_HAL_Driver/ based on the .ioc file. After a couple of seconds your project will be ready for building.

# Readings/watchings
* [Two-Wire Automotive Hall Effect Sensors Introduction - Product Training Module](https://www.youtube.com/watch?v=tbkrJmo8Fqg) (Diodes Incorporated)
* [Tesla Model Y (2022) window lift motor](https://github.com/ufnalski/tesla_model_y_window_lift_motor_l432kc)
* [Two-Wire Unipolar Vertical Hall-Effect Switches with Advanced Diagnostics](https://www.allegromicro.com/-/media/files/datasheets/a113x-datasheet.pdf) (Allegro MicroSystems)
* [Incremental/quadrature encoder pulse timing for speed calculation](https://github.com/ufnalski/incremental_encoder_pulse_timing_l432kc)
* [web-serial-plotter](https://github.com/sekigon-gonnoc/web-serial-plotter) (sekigon-gonnoc)

# Call to action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2025_dzien_popularyzacji_matematyki/Dzien_Popularyzacji_Matematyki_2025.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), [Haase Industries](https://www.youtube.com/@h1tec), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them! Promote [README-driven learning](http://ufnalski.edu.pl/proceedings/sene2025/Ufnalski_PE_formatted_SENE_2025.pdf) :sunglasses:

> [!WARNING]
> Feedback control systems - do try them at home :grey_exclamation:

220+ challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned!
