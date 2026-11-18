import numpy as np

R = 2.5
km = 0.1412
ts = 0.0774

V = np.array( [9.80,
                19.61,
                29.41,
                39.22,
                44.12,
                50.0])

omega = np.array( [60 * np.pi,
                   454 * np.pi / 5,
                   508 * np.pi / 5,
                   319 * np.pi / 3,
                   539 * np.pi / 5,
                   111 * np.pi 
                   ])

b_m = (((km * V - km**2 * omega) / R) - ts) / omega

print(b_m)
print("b_m = ", np.average(b_m))