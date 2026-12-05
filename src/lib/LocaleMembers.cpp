/* libstdc++ 3.3.3 generic-locale members: collate_members.cc, messages_members.cc,
   monetary_members.cc, numeric_members.cc and time_members.cc (config/locale/generic). The
   "C" locale is the only one the PSP library has, so each specialization fills in the C
   locale's values. */

#define _IN_GCC_LIB
#include <locale>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <clocale>

namespace std {

/* ---- collate_members.cc ---- */

/* @implements 0x1514a4 us _ZNKSt7collateIcE10_M_compareEPKcS2_ */
template <>
int collate<char>::_M_compare(const char *__one, const char *__two) const
{
    int __cmp = strcoll(__one, __two);
    return (__cmp >> (8 * sizeof(int) - 2)) | (__cmp != 0);
}

/* @implements 0x1514d0 us _ZNKSt7collateIcE12_M_transformEPcPKcj */
template <>
size_t collate<char>::_M_transform(char *__to, const char *__from, size_t __n) const
{
    return strxfrm(__to, __from, __n);
}

/* ---- messages_members.cc ---- */

/* @implements 0x1514f4 us _ZNKSt8messagesIcE6do_getEiiiRKSs */
template <>
string messages<char>::do_get(catalog, int, int, const string &__dfault) const
{
    return __dfault;
}

/* ---- monetary_members.cc ---- */

/* @implements 0x151520 us _ZNSt10money_base20_S_construct_patternEccc */
money_base::pattern money_base::_S_construct_pattern(char, char, char)
{
    return _S_default_pattern;
}

/* @implements 0x15157c us _ZNSt10moneypunctIcLb1EE24_M_initialize_moneypunctEPiPKc */
template <>
void moneypunct<char, true>::_M_initialize_moneypunct(__c_locale, const char *)
{
    _M_decimal_point = '.';
    _M_thousands_sep = ',';
    _M_grouping = "";
    _M_curr_symbol = "";
    _M_positive_sign = "";
    _M_negative_sign = "";
    _M_frac_digits = 0;
    _M_pos_format = money_base::_S_default_pattern;
    _M_neg_format = money_base::_S_default_pattern;
}

/* @implements 0x1515f8 us _ZNSt10moneypunctIcLb0EE24_M_initialize_moneypunctEPiPKc */
template <>
void moneypunct<char, false>::_M_initialize_moneypunct(__c_locale, const char *)
{
    _M_decimal_point = '.';
    _M_thousands_sep = ',';
    _M_grouping = "";
    _M_curr_symbol = "";
    _M_positive_sign = "";
    _M_negative_sign = "";
    _M_frac_digits = 0;
    _M_pos_format = money_base::_S_default_pattern;
    _M_neg_format = money_base::_S_default_pattern;
}

/* @implements 0x151674 us _ZNSt10moneypunctIcLb1EED2Ev */
/* @implements 0x15169c us _ZNSt10moneypunctIcLb1EED1Ev */
/* @implements 0x1516c4 us _ZNSt10moneypunctIcLb1EED0Ev */
template <>
moneypunct<char, true>::~moneypunct()
{
}

/* @implements 0x1516fc us _ZNSt10moneypunctIcLb0EED2Ev */
/* @implements 0x151724 us _ZNSt10moneypunctIcLb0EED1Ev */
/* @implements 0x15174c us _ZNSt10moneypunctIcLb0EED0Ev */
template <>
moneypunct<char, false>::~moneypunct()
{
}

/* ---- numeric_members.cc ---- */

/* @implements 0x151784 us _ZNSt8numpunctIcE22_M_initialize_numpunctEPi */
template <>
void numpunct<char>::_M_initialize_numpunct(__c_locale)
{
    _M_decimal_point = '.';
    _M_thousands_sep = ',';
    _M_grouping = "";
    _M_truename = "true";
    _M_falsename = "false";
}

/* @implements 0x1517bc us _ZNSt8numpunctIcED2Ev */
/* @implements 0x1517e4 us _ZNSt8numpunctIcED1Ev */
/* @implements 0x15180c us _ZNSt8numpunctIcED0Ev */
template <>
numpunct<char>::~numpunct()
{
}

/* ---- time_members.cc ---- */

/* @implements 0x151844 us _ZNKSt11__timepunctIcE6_M_putEPcjPKcPK2tm */
template <>
void __timepunct<char>::_M_put(char *__s, size_t __maxlen, const char *__format,
                               const tm *__tm) const
{
    char *__old = strdup(setlocale(LC_ALL, NULL));
    setlocale(LC_ALL, _M_name_timepunct);
    strftime(__s, __maxlen, __format, __tm);
    setlocale(LC_ALL, __old);
    free(__old);
}

/* @implements 0x1518e8 us _ZNSt11__timepunctIcE23_M_initialize_timepunctEPi */
template <>
void __timepunct<char>::_M_initialize_timepunct(__c_locale)
{
    _M_date_format = "%m/%d/%y";
    _M_date_era_format = "%m/%d/%y";
    _M_time_format = "%H:%M:%S";
    _M_time_era_format = "%H:%M:%S";
    _M_date_time_format = "";
    _M_date_time_era_format = "";
    _M_am = "AM";
    _M_pm = "PM";
    _M_am_pm_format = "";

    // Day names, starting with "C"'s Sunday.
    _M_day1 = "Sunday";
    _M_day2 = "Monday";
    _M_day3 = "Tuesday";
    _M_day4 = "Wednesday";
    _M_day5 = "Thursday";
    _M_day6 = "Friday";
    _M_day7 = "Saturday";

    // Abbreviated day names, starting with "C"'s Sun.
    _M_day_a1 = "Sun";
    _M_day_a2 = "Mon";
    _M_day_a3 = "Tue";
    _M_day_a4 = "Wed";
    _M_day_a5 = "Thu";
    _M_day_a6 = "Fri";
    _M_day_a7 = "Sat";

    // Month names, starting with "C"'s January.
    _M_month01 = "January";
    _M_month02 = "February";
    _M_month03 = "March";
    _M_month04 = "April";
    _M_month05 = "May";
    _M_month06 = "June";
    _M_month07 = "July";
    _M_month08 = "August";
    _M_month09 = "September";
    _M_month10 = "October";
    _M_month11 = "November";
    _M_month12 = "December";

    // Abbreviated month names, starting with "C"'s Jan.
    _M_month_a01 = "Jan";
    _M_month_a02 = "Feb";
    _M_month_a03 = "Mar";
    _M_month_a04 = "Apr";
    _M_month_a05 = "May";
    _M_month_a06 = "Jun";
    _M_month_a07 = "July";
    _M_month_a08 = "Aug";
    _M_month_a09 = "Sep";
    _M_month_a10 = "Oct";
    _M_month_a11 = "Nov";
    _M_month_a12 = "Dec";
}

}
