package com.example.sensorapplication.sensors;


class WekaClassifier {

    public static double classify(Object[] i)
            throws Exception {

        double p = Double.NaN;
        p = WekaClassifier.N7d95b67b17(i);
        return p;
    }

static double N7d95b67b17(Object []i) {
        double p = Double.NaN;
        if (i[4] == null) {
            p = 1;
        } else if (((Double) i[4]).doubleValue() <= 6.5672793) {
            p = WekaClassifier.N523e3b7b18(i);
        } else if (((Double) i[4]).doubleValue() > 6.5672793) {
            p = 0;
        }
        return p;
    }
    static double N523e3b7b18(Object []i) {
        double p = Double.NaN;
        if (i[5] == null) {
            p = 2;
        } else if (((Double) i[5]).doubleValue() <= 0.919794) {
            p = WekaClassifier.N40e155fe19(i);
        } else if (((Double) i[5]).doubleValue() > 0.919794) {
            p = WekaClassifier.N47b1a4ae22(i);
        }
        return p;
    }
    static double N40e155fe19(Object []i) {
        double p = Double.NaN;
        if (i[2] == null) {
            p = 2;
        } else if (((Double) i[2]).doubleValue() <= 2.312663) {
            p = WekaClassifier.N3401e02d20(i);
        } else if (((Double) i[2]).doubleValue() > 2.312663) {
            p = 4;
        }
        return p;
    }
    static double N3401e02d20(Object []i) {
        double p = Double.NaN;
        if (i[9] == null) {
            p = 2;
        } else if (((Double) i[9]).doubleValue() <= 1.1139816) {
            p = 2;
        } else if (((Double) i[9]).doubleValue() > 1.1139816) {
            p = WekaClassifier.N6477aeb821(i);
        }
        return p;
    }
    static double N6477aeb821(Object []i) {
        double p = Double.NaN;
        if (i[12] == null) {
            p = 2;
        } else if (((Double) i[12]).doubleValue() <= 0.023365594) {
            p = 2;
        } else if (((Double) i[12]).doubleValue() > 0.023365594) {
            p = 1;
        }
        return p;
    }
    static double N47b1a4ae22(Object []i) {
        double p = Double.NaN;
        if (i[7] == null) {
            p = 1;
        } else if (((Double) i[7]).doubleValue() <= 9.933917) {
            p = WekaClassifier.Ndb5470323(i);
        } else if (((Double) i[7]).doubleValue() > 9.933917) {
            p = WekaClassifier.N7a15e86b30(i);
        }
        return p;
    }
    static double Ndb5470323(Object []i) {
        double p = Double.NaN;
        if (i[0] == null) {
            p = 1;
        } else if (((Double) i[0]).doubleValue() <= 3.2145464) {
            p = WekaClassifier.N368ece1024(i);
        } else if (((Double) i[0]).doubleValue() > 3.2145464) {
            p = WekaClassifier.Na8fe3829(i);
        }
        return p;
    }
    static double N368ece1024(Object []i) {
        double p = Double.NaN;
        if (i[9] == null) {
            p = 2;
        } else if (((Double) i[9]).doubleValue() <= 1.1752774) {
            p = 2;
        } else if (((Double) i[9]).doubleValue() > 1.1752774) {
            p = WekaClassifier.N6f55a41725(i);
        }
        return p;
    }
    static double N6f55a41725(Object []i) {
        double p = Double.NaN;
        if (i[22] == null) {
            p = 4;
        } else if (((Double) i[22]).doubleValue() <= -3.840357) {
            p = WekaClassifier.N250bf98726(i);
        } else if (((Double) i[22]).doubleValue() > -3.840357) {
            p = WekaClassifier.N2212f7a27(i);
        }
        return p;
    }
    static double N250bf98726(Object []i) {
        double p = Double.NaN;
        if (i[0] == null) {
            p = 1;
        } else if (((Double) i[0]).doubleValue() <= -1.2634851) {
            p = 1;
        } else if (((Double) i[0]).doubleValue() > -1.2634851) {
            p = 4;
        }
        return p;
    }
    static double N2212f7a27(Object []i) {
        double p = Double.NaN;
        if (i[12] == null) {
            p = 1;
        } else if (((Double) i[12]).doubleValue() <= -0.0865854) {
            p = WekaClassifier.N429f8f6028(i);
        } else if (((Double) i[12]).doubleValue() > -0.0865854) {
            p = 1;
        }
        return p;
    }
    static double N429f8f6028(Object []i) {
        double p = Double.NaN;
        if (i[17] == null) {
            p = 2;
        } else if (((Double) i[17]).doubleValue() <= 0.8295974) {
            p = 2;
        } else if (((Double) i[17]).doubleValue() > 0.8295974) {
            p = 1;
        }
        return p;
    }
    static double Na8fe3829(Object []i) {
        double p = Double.NaN;
        if (i[21] == null) {
            p = 4;
        } else if (((Double) i[21]).doubleValue() <= 1.6033472) {
            p = 4;
        } else if (((Double) i[21]).doubleValue() > 1.6033472) {
            p = 1;
        }
        return p;
    }
    static double N7a15e86b30(Object []i) {
        double p = Double.NaN;
        if (i[11] == null) {
            p = 1;
        } else if (((Double) i[11]).doubleValue() <= 18.97269) {
            p = 1;
        } else if (((Double) i[11]).doubleValue() > 18.97269) {
            p = 3;
        }
        return p;
    }
}

