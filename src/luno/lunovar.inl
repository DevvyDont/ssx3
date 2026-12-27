// cLunoVar's tests and operators, for the virtual machine. An int and a float together take the left one's type; the
// types that don't go together give nil, or 0 for a comparison.

namespace luno {

inline int cLunoVar::isTrue() const
{
    if (Type == eLunoVar_Nil) {
        return 0;
    }
    if (Type == eLunoVar_Int) {
        return Data.Int != 0;
    }
    if (Type == eLunoVar_Float) {
        return Data.Float != 0.0f;
    }
    if (Type == eLunoVar_Index) {
        return Data.Index != 0;
    }
    return 1;
}

inline int cLunoVar::isFalse() const
{
    if (Type == eLunoVar_Nil) {
        return 1;
    }
    if (Type == eLunoVar_Int) {
        return Data.Int == 0;
    }
    if (Type == eLunoVar_Float) {
        return Data.Float == 0.0f;
    }
    if (Type == eLunoVar_Index) {
        return Data.Index == 0;
    }
    return 0;
}

inline int cLunoVar::operator!=(const cLunoVar& a) const
{
    if (a.Type == Type) {
        return Data.Int != a.Data.Int;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return Data.Float != (float)a.Data.Int;
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return Data.Int != (int)a.Data.Float;
    }
    if (Type == eLunoVar_Index && a.Type == eLunoVar_Int) {
        return Data.Int != a.Data.Int;
    }
    return 0;
}

inline int cLunoVar::operator>=(const cLunoVar& a) const
{
    if (a.Type == Type) {
        return Data.Int >= a.Data.Int;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return Data.Float >= (float)a.Data.Int;
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return Data.Int >= (int)a.Data.Float;
    }
    if (Type == eLunoVar_Index && a.Type == eLunoVar_Int) {
        return Data.Index >= a.Data.Index;
    }
    return 0;
}

inline int cLunoVar::operator>(const cLunoVar& a) const
{
    if (a.Type == Type) {
        return Data.Int > a.Data.Int;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return Data.Float > (float)a.Data.Int;
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return Data.Int > (int)a.Data.Float;
    }
    if (Type == eLunoVar_Index && a.Type == eLunoVar_Int) {
        return Data.Index > a.Data.Index;
    }
    return 0;
}

inline int cLunoVar::operator<=(const cLunoVar& a) const
{
    if (a.Type == Type) {
        return Data.Int <= a.Data.Int;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return Data.Float <= (float)a.Data.Int;
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return Data.Int <= (int)a.Data.Float;
    }
    if (Type == eLunoVar_Index && a.Type == eLunoVar_Int) {
        return Data.Index <= a.Data.Index;
    }
    return 0;
}

inline int cLunoVar::operator<(const cLunoVar& a) const
{
    if (a.Type == Type) {
        return Data.Int < a.Data.Int;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return Data.Float < (float)a.Data.Int;
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return Data.Int < (int)a.Data.Float;
    }
    if (Type == eLunoVar_Index && a.Type == eLunoVar_Int) {
        return Data.Index < a.Data.Index;
    }
    return 0;
}

inline int cLunoVar::operator&&(const cLunoVar& a) const
{
    if (a.Type == eLunoVar_Nil) {
        return 0;
    }
    if (Type == eLunoVar_Nil) {
        return 0;
    }
    return Data.Int != 0 && a.Data.Int != 0;
}

inline int cLunoVar::operator||(const cLunoVar& a) const
{
    if (a.Type == eLunoVar_Nil) {
        if (Type == eLunoVar_Nil) {
            return 0;
        }
        return Data.Int != 0;
    }
    if (Type == eLunoVar_Nil) {
        return 0;
    }
    return Data.Int != 0 || a.Data.Int != 0;
}

inline cLunoVar cLunoVar::operator!() const
{
    if (Type == eLunoVar_Nil) {
        return gLunoNil;
    }
    if (Type == eLunoVar_Int) {
        return cLunoVar(Data.Int == 0);
    }
    if (Type == eLunoVar_Float) {
        return cLunoVar(Data.Float == 0.0f);
    }
    return gLunoNil;
}

inline cLunoVar cLunoVar::operator-() const
{
    if (Type == eLunoVar_Nil) {
        return gLunoNil;
    }
    if (Type == eLunoVar_Int) {
        return cLunoVar(-Data.Int);
    }
    if (Type == eLunoVar_Float) {
        return cLunoVar(-Data.Float);
    }
    return gLunoNil;
}

inline cLunoVar cLunoVar::operator+(const cLunoVar& a) const
{
    if (a.Type == Type) {
        if (Type == eLunoVar_Float) {
            return cLunoVar(Data.Float + a.Data.Float);
        }
        if (Type == eLunoVar_Int) {
            return cLunoVar(Data.Int + a.Data.Int);
        }
        if (Type == eLunoVar_Index) {
            return cLunoVar(Data.Index + a.Data.Index);
        }
        return gLunoNil;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return cLunoVar(Data.Float + (float)a.Data.Int);
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return cLunoVar(Data.Int + (int)a.Data.Float);
    }
    return gLunoNil;
}

inline cLunoVar cLunoVar::operator-(const cLunoVar& a) const
{
    if (a.Type == Type) {
        if (Type == eLunoVar_Float) {
            return cLunoVar(Data.Float - a.Data.Float);
        }
        if (Type == eLunoVar_Int) {
            return cLunoVar(Data.Int - a.Data.Int);
        }
        return gLunoNil;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return cLunoVar(Data.Float - (float)a.Data.Int);
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return cLunoVar(Data.Int - (int)a.Data.Float);
    }
    return gLunoNil;
}

inline cLunoVar cLunoVar::operator*(const cLunoVar& a) const
{
    if (a.Type == Type) {
        if (Type == eLunoVar_Float) {
            return cLunoVar(Data.Float * a.Data.Float);
        }
        if (Type == eLunoVar_Int) {
            return cLunoVar(Data.Int * a.Data.Int);
        }
        return gLunoNil;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return cLunoVar(Data.Float * (float)a.Data.Int);
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return cLunoVar(Data.Int * (int)a.Data.Float);
    }
    return gLunoNil;
}

inline cLunoVar cLunoVar::operator/(const cLunoVar& a) const
{
    if (a.Type == Type) {
        if (Type == eLunoVar_Float) {
            return cLunoVar(Data.Float / a.Data.Float);
        }
        if (Type == eLunoVar_Int) {
            return cLunoVar(Data.Int / a.Data.Int);
        }
        return gLunoNil;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return cLunoVar(Data.Float / (float)a.Data.Int);
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return cLunoVar(Data.Int / (int)a.Data.Float);
    }
    return gLunoNil;
}

inline cLunoVar cLunoVar::operator%(const cLunoVar& a) const
{
    if (a.Type == Type) {
        if (Type == eLunoVar_Int) {
            return cLunoVar(Data.Int % a.Data.Int);
        }
        return gLunoNil;
    }
    return gLunoNil;
}

// Not implemented for any types.
inline cLunoVar cLunoVar::operator^(const cLunoVar& a) const
{
    if (a.Type == Type) {
        return gLunoNil;
    }
    return gLunoNil;
}

} // namespace luno
