The search.js file found in the same folder as this text file is taken from  https://github.com/divideconcept/DoxygenDeepSearch

It replaces Doxygen's search.js to add full-text search capbilities to our online help system. 
The file is copied via the "BuildDocumentation.bat" script files that are scattered throughout the ARP file system. 
Refer to the DeepSearch web site and the batch files for more information.

Our copy is changed: it doesn't use jQuery, because the pages of newer versions of Doxygen don't have it. Keep this change when search.js is updated.
