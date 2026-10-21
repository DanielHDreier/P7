// Sensor Fusion with Kalman Filter

// Input: IMU data (ax, ay, az, gx, gy, gz, mx, my, mz, temp, timestamp)
// Input: Motion data (x, y, z, timestamp)
// Output: Estimated State vector (x, y, z, vx, vy, vz, roll, pitch, yaw)

// a: Accelerometer readings in m/s^2
// g: Gyroscope readings in rad/s
// temp: Temperature readings in degrees Celsius
// m: Magnetometer readings in microteslas

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cstdint>

using namespace std;

vector<int16_t> ax, ay, az, gx, gy, gz, mx, my, mz, temp;

int txtToVector()
{
    string imu_data = "Kalman_Fusion\\IMU_data.txt";
    ifstream file(imu_data);

    if (!file.is_open())
    {
        cerr << "Failed to open the file: " << imu_data << endl;
        return 1;
    }

    string line;
    getline(file, line);
    getline(file, line);

    while (getline(file, line))
    {
        stringstream ss(line);
        string val;
        int16_t row[6]{};
        bool valid_row = true;

        for (int i = 0; i < 6; ++i)
        {
            if (!getline(ss, val, ','))
            {
                valid_row = false;
                break;
            }

            try
            {
                row[i] = static_cast<int16_t>(stoi(val));
            }
            catch (const invalid_argument &)
            {
                valid_row = false;
                break;
            }
            catch (const out_of_range &)
            {
                valid_row = false;
                break;
            }
        }

        if (!valid_row)
        {
            cerr << "Skipping invalid row: " << line << endl;
            continue;
        }

        ax.push_back(row[0]);
        ay.push_back(row[1]);
        az.push_back(row[2]);
        gx.push_back(row[3]);
        gy.push_back(row[4]);
        gz.push_back(row[5]);
    }
    return 0;
}

// EKF - Basic Entended Kalman Filter
int EKF()
{

    // prediction
    x_hat_t = f(x_hat_tm1)

    // update
}

// ESKF with stochastic cloning - Error-State Kalman filter

// InEKF - Invariant EKF
