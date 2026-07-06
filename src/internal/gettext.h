#ifndef GETTEXT_H
#define GETTEXT_H

#define _(message) (message)
#define Q_(singular, plural, count) ((count) == 1 ? (singular) : (plural))

#endif
