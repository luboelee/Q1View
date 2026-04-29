#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <ctype.h>
#include <regex>

#include "QCommon.h"
#include "QDebug.h"

#include "QViewerCmn.h"
#include "qimage_cs.h"

namespace q1 {

static inline bool isdouble(int C)
{
	return isdigit(C) || (char)C == '.';
}

int image_parse_num(const char *str, int *num)
{
	int ret = 0;
	long val;
	char *endptr;

	val = strtol(str, &endptr, 10);

	/* check for various possible errors */
	if ((errno == ERANGE && (val == LONG_MAX || val == LONG_MIN))
			|| (errno != 0 && val == 0))
	{
		perror("strtol");

		ret = -EINVAL;
		goto failed_strtol;
	}

	if (endptr == str)
	{
		LOGWRN("no digits were found");

		ret = -EINVAL;
		goto failed_strtol;
	}

	*num = (int)val;

failed_strtol:

	return ret;
}

bool image_parse_w_h(const char *str, int& width, int& height)
{
	std::regex res_regex(R"((\d+)(?:_?[xX]_?|_)(\d+))");
	std::smatch match;

	std::string filename = str;
	std::string::const_iterator searchStart(filename.cbegin());

	const int32_t kMaxLength = 11520;
	const int32_t kMinLength = 16;

	while (std::regex_search(searchStart, filename.cend(), match, res_regex)) {
		bool has_adjacent_letter = false;

		if (match[1].first != filename.cbegin()) {
			unsigned char prev_c = *(match[1].first - 1);
			if (std::isalpha(prev_c)) {
				has_adjacent_letter = true;
			}
		}

		if (match[2].second != filename.cend()) {
			unsigned char next_c = *match[2].second;
			if (std::isalpha(next_c)) {
				has_adjacent_letter = true;
			}
		}

		if (!has_adjacent_letter) {
			try {
				int w = std::stoi(match[1].str());
				int h = std::stoi(match[2].str());

				if (w <= kMaxLength && w >= kMinLength && h <= kMaxLength && h >= kMinLength) {
					width = w;
					height = h;
					return true;
				}
			}
			catch (const std::exception& e) {
			}
		}

		searchStart = match[1].second;
	}

	return false;
}

int image_parse_arg(char *str, int *num, const char *key)
{
    char *ptr, *tmp;

    ptr = str;

    do
    {
        tmp = strstr(ptr, key);
        if (tmp == NULL || tmp == str || !isdigit((int)tmp[-1]))
            goto find_next;

        tmp--;

        while (tmp >= ptr && isdigit((int)*tmp))
            tmp--;

        image_parse_num(tmp + 1, num);

        return 0; /* found */

find_next:
        ptr = tmp + 2;
    } while (tmp);

    return 1; /* couldn't find */
}

int image_parse_arg(char* str, double* num, const char* key)
{
	char* ptr, * tmp;

	ptr = str;

	do
	{
		std::string str;
		const char *ref = tmp = strstr(ptr, key);
		if (tmp == NULL || tmp == str || !isdouble((int)tmp[-1]))
			goto find_next;

		tmp--;

		while (tmp >= ptr && isdouble((int)*tmp))
			tmp--;

		for (char* c = tmp + 1; c < ref; c++) {
			str += *c;
		}
		*num = std::stod(str);

		return 0; /* found */

find_next:
		ptr = tmp + 2;
	} while (tmp);

	return 1; /* couldn't find */
}

static int qimage_strlen_compare(const void *a, const void *b)
{
	struct qcsc_info *l = (struct qcsc_info *)a;
	struct qcsc_info *r = (struct qcsc_info *)b;

	return (int)strlen(r->name) - (int)strlen(l->name);
}

void image_sort_cs(struct qcsc_info *ci)
{
	memcpy(ci, qcsc_info_table, sizeof(qcsc_info_table));

	qsort(ci, ARRAY_SIZE(qcsc_info_table), sizeof(struct qcsc_info),
		qimage_strlen_compare);
}

/*
 * find color space in name
 *
 * NOTE: 1. name should not be NULL
 *       2. should be used after qimage_sort_cs
 */
const struct qcsc_info * const image_find_cs(const struct qcsc_info *ci,
                                             const char *name)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(qcsc_info_table); i++)
	{
		const char *buf = strstr(name, ci[i].name);

		if (buf)
			return ci + i;
	}

	return NULL;
}

const struct qcsc_info* const image_next_cs(const struct qcsc_info* const ci, int cs)
{
	const int limit = ARRAY_SIZE(qcsc_info_table);
	for (int i = 0; i < limit; i++)
	{
		if (ci[i].cs == cs)
		{
			int idx = (i + 1) % limit;
			return ci + idx;
		}
	}

	return nullptr;
}

const char *image_find_cs_name(struct qcsc_info *ci, int cs)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(qcsc_info_table); i++)
	{
		if (ci[i].cs == cs)
			return ci[i].name;
	}

	return NULL;
}

int image_resolution_idx(int w_ref, int h_ref)
{
	int i;
	for (i = 0; i < ARRAY_SIZE(resolution_info_table); i++)
	{
		int w = 0, h = 0;

		bool ret = image_parse_w_h(resolution_info_table[i], w, h);
		if (ret && w_ref == w && h_ref == h)
			return i;
	}

	return -1;
}

} // namespace q1