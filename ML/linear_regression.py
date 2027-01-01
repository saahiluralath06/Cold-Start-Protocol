import numpy as np
import matplotlib.pyplot as plt

class LinearRegression:
    #defining variables first
    lr = None
    n_iters = None
    X_data = None
    Y_data = None
    shape_m = None
    shape_n = None
    Theta_n = None
    Theta = None


    def __init__(self, lr = 0.001, n_iters = 1000):
        self.lr = lr
        self.n_iters = n_iters

    def train(self, X_data, Y_data): # both inputs will be 2d arrays

        self.X_data = np.array(X_data)
        self.Y_data = np.array(Y_data)

        self.shape_m, self.shape_n = np.shape(self.X_data)

        self.Theta_n = np.zeros(self.shape_m)
        self.Theta = np.zeros(self.shape_m)

        for i in range(0, self.n_iters):
            grad = 0

            for n in range(0, self.shape_n):
                grad = grad + ((np.dot(self.Theta, self.X_data[:, n]) - self.Y_data[n]))*self.X_data[:, n]

            grad = grad*1/self.shape_n
            self.Theta_n = self.Theta - self.lr*grad
            self.Theta = self.Theta_n
            if i%10 == 0:
                print(self.Theta)

        return self.Theta

    def predict(self, X_column, weights):
        return np.dot(X_column, weights)


