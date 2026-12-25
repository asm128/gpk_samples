#define GPK_STDOUT_LOG_ENABLED

#include "gpk_xml_reader.h"
#include "gpk_file.h"

#include <cstdio>

::gpk::s2_t xmlTestDoc(::gpk::vcc xmlDoc) {
	printf("\nTest XML: %s\n", xmlDoc.begin());
	printf("-------------------\n");

	::gpk::SXMLReader reader;
	ef_if(xmlParse(reader, xmlDoc), "%s", "Failed to parse %s.", ::gpk::toString(xmlDoc).begin());
	printf("\nNest level: %i", reader.StateRead.NestLevel);
	printf("\nToken count: %i", reader.Token.size());
	printf("\nTokens:");
	for(::gpk::u2_t iToken = 0; iToken < reader.Token.size(); ++iToken) {
		printf("\n-------------------");
		const ::gpk::SXMLToken	& token = reader.Token[iToken];
		printf("\nType: %i (%s)"		, token.Type, ::gpk::get_value_label(token.Type).begin());
		printf("\nValue: '%s'"			, ::gpk::toString({&xmlDoc[token.Range.Offset], token.Range.Count}).begin());
		printf("\nOffset: %i"			, token.Range.Offset);
		printf("\nLength: %i"			, token.Range.Count);
		printf("\nParent: %i"			, token.Parent);
		printf("\nParent type: %i (%s)"
			, (-1 != token.Parent) ? reader.Token[token.Parent].Type : -1
			, (-1 != token.Parent) ? ::gpk::get_value_label(reader.Token[token.Parent].Type).begin() : ""
			);
	}
	return 0;
}

::gpk::s2_t xmlTestFile(::gpk::vcs xmlFilename) {
	::gpk::apod<::gpk::sc_t> testXmlFile = {};
	printf("\ntesting file '%s'", ::gpk::toString(xmlFilename).begin());
	::gpk::fileToMemory(xmlFilename, testXmlFile);
	return xmlTestDoc(testXmlFile);
}

::gpk::s2_t main(::gpk::s2_t argc, ::gpk::sc_t** argv) {
	if(argc > 1) {
		const ::gpk::vcs testXmlFilename = ::gpk::vcs{argv[1], (::gpk::u2_t)strlen(argv[1])};
	}
	else {
		const ::gpk::vcs testXmlFilenames[] =
			{ "emptynode.xml"
			, "simplenode.xml"
			, "simpleattr.xml"
			, "nestednode.xml"
			, "nestedattr.xml"
			, "children.xml"
			, "bookstore.xml"
			};
		for(auto fn : testXmlFilenames) {
			printf("\n----------------\n");
			xmlTestFile(fn);
		}
	}

	return 0;
}