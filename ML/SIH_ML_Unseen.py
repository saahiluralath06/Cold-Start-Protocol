import csv
import numpy as np
import matplotlib.pyplot as plt
import linear_regression as magic

training_data = list(csv.reader(open("Matlab_Twin_ver_1_set_1_X_Cold.csv")))

training_data = np.array(training_data[18:])
T_pack = training_data[:, 1]
T_bar = training_data[:, 2]
T_amb = training_data[:, 3]
P_int = training_data[:, 5]
t = training_data[:, 0]

P_int  = P_int.astype(float)
T_bar  = T_bar.astype(float)
T_pack = T_pack.astype(float)
T_amb  = T_amb.astype(float)
t = t.astype(float)
deltaTbyt = np.zeros(270)

X_data = np.array([P_int, T_bar - T_pack, T_pack-T_amb])

for i in range(0, 269):
    deltaTbyt[i] = (T_pack[i+1] - T_pack[i])*1/(t[i+1] - t[i]) # this is Y

Y_data = np.array(deltaTbyt)
X_data = X_data[:, :-1]

regression = magic.LinearRegression(0.5e-3, 20000)
weights = np.zeros(3)
weights = magic.LinearRegression.train(regression, X_data, Y_data)

data_to_predict = list(csv.reader(open("Matlab_Twin_ver_1_set_1_V_Cold.csv")))
data_to_predict = data_to_predict[18:]

data_to_predict = np.array(data_to_predict)

T_pack = data_to_predict[:, 1]
T_bar = data_to_predict[:, 2]
T_amb = data_to_predict[:, 3]
P_int = data_to_predict[:, 5]
t = data_to_predict[:, 0]

P_int  = P_int.astype(float)
T_bar  = T_bar.astype(float)
T_pack = T_pack.astype(float)
T_amb  = T_amb.astype(float)
t = t.astype(float)

T_pred = np.zeros(len(t))
T_pred[0] = T_pack[0]
T_predlast = T_pack[0]
X_data = np.array([P_int, T_bar - T_predlast, T_predlast-T_amb])

for i in range(0, len(t) - 1):
    T_pred[i+1] = T_predlast + magic.LinearRegression.predict(regression, X_data[:, i], weights)*10
    T_predlast = T_pred[i+1]
    X_data = np.array([P_int, T_bar - T_predlast, T_predlast-T_amb])

plt.plot(t, T_pred, color = "red")
plt.plot(t, T_pack)
plt.show()

mse = 0

for i in range(0, len(t)):
    mse = mse + abs((T_pred[i] - T_pack[i])**2)

mse = mse/len(t)

print(mse)
