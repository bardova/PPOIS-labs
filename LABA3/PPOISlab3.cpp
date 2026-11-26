#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <ctime>
#include <cctype>
#include <utility>
#include "PPOISlab3.h"

LibraryException::LibraryException(const std::string& msg)
    : std::runtime_error(msg) {}

BookNotFoundException::BookNotFoundException()
    : LibraryException("Book not found in catalog") {}

BookUnavailableException::BookUnavailableException()
    : LibraryException("Book copy is unavailable for loan") {}

UserNotFoundException::UserNotFoundException()
    : LibraryException("User not found") {}

UserBlockedException::UserBlockedException()
    : LibraryException("User account is blocked") {}

LoanLimitExceededException::LoanLimitExceededException()
    : LibraryException("Loan limit exceeded") {}

OverdueFineException::OverdueFineException()
    : LibraryException("Unpaid overdue fine") {}

InvalidIsbnException::InvalidIsbnException()
    : LibraryException("Invalid ISBN") {}

InventoryMismatchException::InventoryMismatchException()
    : LibraryException("Inventory mismatch detected") {}

ReservationExpiredException::ReservationExpiredException()
    : LibraryException("Reservation expired") {}

PaymentFailedException::PaymentFailedException()
    : LibraryException("Payment failed") {}

AccessDeniedException::AccessDeniedException()
    : LibraryException("Access denied") {}

// ---- Date ----
bool Date::isValid() const {
    if (year < 1 || month < 1 || month > 12 || day < 1) return false;
    static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = dim[month - 1];
    if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0))
        maxDay = 29;
    return day <= maxDay;
}

int Date::toDays() const {
    // Дни с 1970-01-01 (Howard Hinnant, civil_from_days, инвертированная).
    int y = year - (month <= 2 ? 1 : 0);
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = static_cast<unsigned>(y - era * 400);
    unsigned doy = (153u * static_cast<unsigned>(month + (month > 2 ? -3 : 9)) + 2u) / 5u
                   + static_cast<unsigned>(day) - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + static_cast<int>(doe) - 719468;
}

// ---- Address ----
bool Address::validatePostal() const {
    if (postalCode.size() < 4 || postalCode.size() > 10) return false;
    return std::all_of(postalCode.begin(), postalCode.end(),
                       [](unsigned char c) { return std::isdigit(c) != 0; });
}

std::string Address::getFullAddress() const {
    std::ostringstream oss;
    oss << country << ", " << city << ", " << street;
    if (!building.empty()) oss << " " << building;
    if (apartment > 0) oss << ", apt. " << apartment;
    oss << ", " << postalCode;
    return oss.str();
}

// ---- Dimensions ----
double Dimensions::getVolume() const {
    return width * height * thickness;
}

// ---- Author ----
Author::Author(std::string id, std::string f, std::string l)
    : authorId(std::move(id)), firstName(std::move(f)), lastName(std::move(l)),
      birthDate{}, biography{} {}

bool Author::validateAuthor() const {
    return !authorId.empty() && !firstName.empty() && !lastName.empty();
}

void Author::archiveAuthorData() {
    biography = "[archived]";
}

// ---- Publisher ----
Publisher::Publisher(std::string id, std::string n)
    : publisherId(std::move(id)), name(std::move(n)), address{},
      contactEmail{}, foundationYear(0) {}

bool Publisher::isReliablePartner() const {
    // Надёжный партнёр: существует давно и есть контакт.
    int age = today().year - foundationYear;
    return foundationYear > 0 && age >= 5 && !contactEmail.empty();
}

// ---- Category ----
Category::Category(std::string code, std::string t)
    : categoryCode(std::move(code)), title(std::move(t)), description{},
      isRestricted(false), shelfLevel(0) {}

bool Category::checkAccess(bool isAdult) const {
    return !isRestricted || isAdult;
}

// ---- BookItem ----
BookItem::BookItem(std::string bc, std::string i, std::string t, BookGenre g, int py)
    : barcode(std::move(bc)), isbn(std::move(i)), title(std::move(t)),
      genre(g), publicationYear(py) {}

bool BookItem::isClassic() const {
    return publicationYear > 0 && publicationYear < 1950;
}

std::string BookItem::exportMetadata() const {
    std::ostringstream oss;
    oss << "ISBN=" << isbn
        << "; barcode=" << barcode
        << "; title=\"" << title << "\""
        << "; year=" << publicationYear;
    return oss.str();
}

// ---- BookCopy ----
BookCopy::BookCopy(std::string id, std::string i, double cost)
    : copyId(std::move(id)), isbn(std::move(i)),
      isReferenceOnly(false), isDamaged(false), replacementCost(cost) {}

bool BookCopy::isAvailableForLoan() const {
    return !isReferenceOnly && !isDamaged;
}

double BookCopy::calculateDepreciation(int years) const {
    if (years <= 0) return replacementCost;
    return replacementCost * std::pow(0.9, years);
}

// ---- Rack ----
Rack::Rack(int num, std::string hall, int cap)
    : rackNumber(num), hallName(std::move(hall)), capacity(cap),
      currentLoad(0), climateControlled(false) {}

bool Rack::hasSpace() const {
    return currentLoad < capacity;
}

double Rack::getUtilizationRate() const {
    return capacity > 0 ? static_cast<double>(currentLoad) / capacity : 0.0;
}

// ---- Shelf ----
Shelf::Shelf(int id, int rack, int maxB, std::string sec)
    : shelfId(id), rackNumber(rack), maxBooks(maxB),
      sectionCode(std::move(sec)), isSpecialCollection(false) {}

bool Shelf::fitsCapacity(int count) const {
    return count >= 0 && count <= maxBooks;
}

// ---- LibraryBranch ----
LibraryBranch::LibraryBranch(std::string id, std::string name, Address loc)
    : branchId(std::move(id)), branchName(std::move(name)),
      location(std::move(loc)), totalHalls(0), isOpen247(false) {}

bool LibraryBranch::validateBranch() const {
    return !branchId.empty() && !branchName.empty() && location.validatePostal();
}

// ---- ReadingRoom ----
ReadingRoom::ReadingRoom(int id, std::string name, int seats, bool comp)
    : roomId(id), roomName(std::move(name)), seatCount(seats),
      hasComputers(comp), occupiedSeats(0) {}

bool ReadingRoom::reserveSeat() {
    if (occupiedSeats < seatCount) { ++occupiedSeats; return true; }
    return false;
}

double ReadingRoom::getOccupancyRate() const {
    return seatCount > 0 ? static_cast<double>(occupiedSeats) / seatCount : 0.0;
}

// ---- Equipment ----
Equipment::Equipment(std::string id, std::string model, std::string room)
    : equipmentId(std::move(id)), modelName(std::move(model)),
      needsMaintenance(false), usageHours(0), roomAssignment(std::move(room)) {}

bool Equipment::isOperational() const {
    return !needsMaintenance && usageHours < 10000;
}

// ---- RFIDTag ----
RFIDTag::RFIDTag(std::string code, std::string barcode)
    : rfidCode(std::move(code)), bookBarcode(std::move(barcode)),
      isActive(true), signalStrength(100), frequency("13.56MHz") {}

bool RFIDTag::checkIntegrity() const {
    return isActive && !rfidCode.empty() && signalStrength > 0;
}

// ---- BarcodeScanner ----
BarcodeScanner::BarcodeScanner(std::string id, std::string fw, std::string loc)
    : scannerId(std::move(id)), firmwareVersion(std::move(fw)),
      isLaserActive(true), scansPerformed(0), stationLocation(std::move(loc)) {}

std::string BarcodeScanner::scanCode(const std::string& code) {
    if (!isLaserActive) throw LibraryException("Barcode scanner laser is inactive");
    if (code.empty()) throw LibraryException("Empty barcode");
    ++scansPerformed;
    return code;
}

// ---- Printer ----
Printer::Printer(std::string id, bool color)
    : printerId(std::move(id)), paperLevel(100), tonerLevel(100),
      isColor(color), pagesPrintedTotal(0) {}

bool Printer::printJob(int pages) {
    if (pages <= 0) return true;
    if (paperLevel < pages || tonerLevel < pages) return false;
    paperLevel -= pages;
    tonerLevel -= pages;
    pagesPrintedTotal += pages;
    return true;
}

void Printer::performCleaningCycle() {
    if (tonerLevel > 0) --tonerLevel;
}

// ---- Terminal ----
Terminal::Terminal(std::string id, std::string ip)
    : terminalId(std::move(id)), isOnline(true), cashBoxBalance(0.0),
      ipAddress(std::move(ip)), transactionCount(0) {}

bool Terminal::dispenseCash(double amount) {
    if (amount <= 0.0 || cashBoxBalance < amount) return false;
    cashBoxBalance -= amount;
    ++transactionCount;
    return true;
}

// ---- Kiosk ----
Kiosk::Kiosk(std::string id, std::string loc)
    : kioskId(std::move(id)), locationName(std::move(loc)),
      touchScreenWorking(true), cardReaderWorking(true), dailySessions(0) {}

bool Kiosk::isFullyOperational() const {
    return touchScreenWorking && cardReaderWorking;
}

// ---- Gate ----
Gate::Gate(std::string id)
    : gateId(std::move(id)), isLocked(true), passageCount(0),
      alarmTriggered(false), directionMode("both") {}

void Gate::triggerAlarm() {
    alarmTriggered = true;
    isLocked = true;
}

void Gate::resetAlarm() {
    alarmTriggered = false;
}

// ---- Camera ----
Camera::Camera(std::string id, std::string res, std::string zone)
    : cameraId(std::move(id)), resolution(std::move(res)),
      isRecording(true), storageUsagePercent(0), zoneName(std::move(zone)) {}

bool Camera::checkHealth() const {
    return isRecording && storageUsagePercent < 90;
}

// ---- ServerNode ----
ServerNode::ServerNode(std::string id, bool primary)
    : nodeId(std::move(id)), cpuLoadPercent(0.0), ramUsageGb(0.0),
      isPrimaryCluster(primary), uptimeHours(0) {}

bool ServerNode::isHealthy() const {
    return cpuLoadPercent < 80.0 && ramUsageGb < 32.0;
}

// ---- BackupSystem ----
BackupSystem::BackupSystem(std::string id, int retention)
    : backupId(std::move(id)), lastBackupDate{},
      autoBackupEnabled(true), archiveRetentionDays(retention), backupSizeMb(0.0) {}

bool BackupSystem::verifyBackupFreshness() const {
    if (!lastBackupDate.isValid()) return false;
    int age = today().toDays() - lastBackupDate.toDays();
    return age >= 0 && age <= archiveRetentionDays;
}

// ---- Firewall ----
Firewall::Firewall(std::string id)
    : firewallId(std::move(id)), blockedIpCount(0),
      ddosProtectionActive(true), rulesCount(0), securityLevel("medium") {}

bool Firewall::inspectPacket(const std::string& packet) const {
    if (packet.empty()) return false;
    static const char* markers[] = {"DROP TABLE", "<script>", "../..", "UNION SELECT"};
    for (const char* m : markers) {
        if (packet.find(m) != std::string::npos) return false;
    }
    return true;
}

// ---- UserAccount ----
UserAccount::UserAccount(std::string id, std::string uname, AccountRole r)
    : accountId(std::move(id)), username(std::move(uname)),
      passwordHash{}, role(r), isBlocked(false) {}

bool UserAccount::authenticate(const std::string& pass) const {
    if (isBlocked) throw UserBlockedException();
    return !passwordHash.empty() && pass == passwordHash;
}

// ---- Reader ----
Reader::Reader(std::string id, std::string uname, std::string ticket, bool student)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Reader),
      readerTicketNumber(std::move(ticket)), activeLoansCount(0),
      accumulatedFines(0.0), isStudent(student) {}

bool Reader::canBorrowMore() const {
    return !isBlocked && activeLoansCount < 5 && accumulatedFines < 100.0;
}

// ---- Librarian ----
Librarian::Librarian(std::string id, std::string uname, std::string empId, std::string shift)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Librarian),
      employeeId(std::move(empId)), workShift(std::move(shift)),
      booksProcessedToday(0), hourlyRate(0.0) {}

// ---- Administrator ----
Administrator::Administrator(std::string id, std::string uname, std::string level)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Administrator),
      adminLevel(std::move(level)), hasRootAccess(false),
      department{}, securityClearance(0) {}

bool Administrator::verifySecurity(int clearance) const {
    return securityClearance >= clearance;
}

// ---- Auditor ----
Auditor::Auditor(std::string id, std::string uname, std::string agency)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Auditor),
      auditAgency(std::move(agency)), licenseExpiry{},
      inspectionsPerformed(0), activeInspectionMode(false) {}

bool Auditor::isLicenseValid() const {
    if (!licenseExpiry.isValid()) return false;
    return licenseExpiry.toDays() >= today().toDays();
}

// ---- Supplier ----
Supplier::Supplier(std::string id, std::string uname, std::string company, std::string contract)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Supplier),
      companyName(std::move(company)), contractNumber(std::move(contract)),
      totalSuppliedValue(0.0), activeOrdersCount(0) {}

// ---- Archivist ----
Archivist::Archivist(std::string id, std::string uname, std::string section)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Archivist),
      archiveSection(std::move(section)), rareBooksManaged(0),
      handlesManuscripts(false), restorationCount(0) {}

bool Archivist::canHandleManuscripts() const {
    return handlesManuscripts;
}

// ---- Director ----
Director::Director(std::string id, std::string uname, std::string office, double budget)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Director),
      officeNumber(std::move(office)), annualBudget(budget),
      staffSupervised(0), executiveApprovalAuthority(false) {}

// ---- Technician ----
Technician::Technician(std::string id, std::string uname, std::string spec, std::string toolkit)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Technician),
      specialization(std::move(spec)), repairsCompleted(0),
      isEmergencyCalloutReady(false), toolKitId(std::move(toolkit)) {}

bool Technician::isReady() const {
    return isEmergencyCalloutReady;
}

// ---- SupportAgent ----
SupportAgent::SupportAgent(std::string id, std::string uname, std::string lang)
    : UserAccount(std::move(id), std::move(uname), AccountRole::Support),
      supportLanguage(std::move(lang)), ticketsResolved(0),
      satisfactionRating(0.0), isChatActive(false) {}

// ---- GuestSession ----
GuestSession::GuestSession(std::string id, std::string ip)
    : sessionId(std::move(id)), ipAddress(std::move(ip)),
      pageViews(0), sessionExpired(false) {}

bool GuestSession::isActive() const {
    return !sessionExpired;
}

// ---- UserProfile ----
UserProfile::UserProfile(std::string id, std::string name, std::string phone, Address addr)
    : profileId(std::move(id)), fullName(std::move(name)),
      phoneNumber(std::move(phone)), homeAddress(std::move(addr)),
      newsletterSubscribed(false) {}

bool UserProfile::isSubscribed() const {
    return newsletterSubscribed;
}

// ---- LoanTransaction ----
LoanTransaction::LoanTransaction(std::string id, std::string rId, std::string cId, Date issue, Date due)
    : transactionId(std::move(id)), readerId(std::move(rId)), bookCopyId(std::move(cId)),
      issueDate(issue), dueDate(due), status(TransactionStatus::Pending) {}

bool LoanTransaction::isOverdue(Date currentDate) const {
    if (status == TransactionStatus::Cancelled || status == TransactionStatus::Expired)
        return false;
    return currentDate.toDays() > dueDate.toDays();
}

// ---- ReturnProcess ----
ReturnProcess::ReturnProcess(std::string id, std::string tId, Date retDate)
    : returnId(std::move(id)), transactionId(std::move(tId)),
      returnDate(retDate), damageDetected(false), fineApplied(0.0) {}

bool ReturnProcess::hasDamage() const {
    return damageDetected;
}

// ---- Reservation ----
Reservation::Reservation(std::string id, std::string rId, std::string bookIsbn, Date expiry)
    : reservationId(std::move(id)), readerId(std::move(rId)),
      isbn(std::move(bookIsbn)), expiryDate(expiry), isFulfilled(false) {}

bool Reservation::isExpired(Date current) const {
    return !isFulfilled && current.toDays() > expiryDate.toDays();
}

// ---- FinePayment ----
FinePayment::FinePayment(std::string id, std::string rId, double amount, Date date)
    : paymentId(std::move(id)), readerId(std::move(rId)),
      amountPaid(amount), paymentDate(date), isSuccessful(false) {}

bool FinePayment::verifyPayment() const {
    return isSuccessful && amountPaid > 0.0;
}

// ---- CatalogSearch ----
CatalogSearch::CatalogSearch(std::string id, std::string query)
    : searchId(std::move(id)), queryKeyword(std::move(query)),
      resultsFound(0), advancedMode(false), filterGenre{} {}

bool CatalogSearch::hasResults() const {
    return resultsFound > 0;
}

// ---- BookAcquisition ----
BookAcquisition::BookAcquisition(std::string id, std::string sId, int count, double cost)
    : acquisitionId(std::move(id)), supplierId(std::move(sId)),
      copiesOrdered(count), totalCost(cost), isDelivered(false) {}

bool BookAcquisition::checkDeliveryStatus() const {
    return isDelivered;
}

// ---- InventoryAudit ----
InventoryAudit::InventoryAudit(std::string id, std::string lId)
    : auditId(std::move(id)), librarianId(std::move(lId)),
      itemsChecked(0), discrepanciesFound(0), auditCompleted(false) {}

bool InventoryAudit::hasDiscrepancies() const {
    return discrepanciesFound > 0;
}

// ---- NotificationDispatcher ----
NotificationDispatcher::NotificationDispatcher(std::string id, NotificationChannel channel)
    : dispatcherId(std::move(id)), defaultChannel(channel),
      queueSize(0), serviceActive(true), sentToday(0) {}

// ---- ReportGenerator ----
ReportGenerator::ReportGenerator(std::string id, std::string type, std::string fmt)
    : reportId(std::move(id)), reportType(std::move(type)),
      includeFinancials(false), totalPagesGenerated(0), format(std::move(fmt)) {}

// ---- MembershipCard ----
MembershipCard::MembershipCard(std::string num, std::string rId, Date issue)
    : cardNumber(std::move(num)), readerId(std::move(rId)),
      issueDate(issue), isActive(true), loyaltyPoints(0) {}

// ---- ReadingStatistics ----
ReadingStatistics::ReadingStatistics(std::string id, std::string rId)
    : statsId(std::move(id)), readerId(std::move(rId)),
      booksReadTotal(0), pagesReadTotal(0), averageRatingGiven(0.0) {}

// ---- BookReview ----
BookReview::BookReview(std::string id, std::string bookIsbn, std::string rId, int rate, std::string comm)
    : reviewId(std::move(id)), isbn(std::move(bookIsbn)), readerId(std::move(rId)),
      rating(rate < 1 ? 1 : (rate > 5 ? 5 : rate)), comment(std::move(comm)) {}

bool BookReview::isPositive() const {
    return rating >= 4;
}

// ---- WishList ----
WishList::WishList(std::string id, std::string rId)
    : wishListId(std::move(id)), readerId(std::move(rId)),
      isbns{}, isPublic(false) {}

bool WishList::containsBook(const std::string& isbn) const {
    return std::find(isbns.begin(), isbns.end(), isbn) != isbns.end();
}

// ---- EventCalendar ----
EventCalendar::EventCalendar(std::string id, std::string title, Date date, int maxA)
    : eventId(std::move(id)), eventTitle(std::move(title)),
      eventDate(date), maxAttendees(maxA), registeredAttendees(0) {}

bool EventCalendar::isFull() const {
    return registeredAttendees >= maxAttendees;
}

// ---- DigitalArchive ----
DigitalArchive::DigitalArchive(std::string id, std::string title, double size)
    : archiveId(std::move(id)), documentTitle(std::move(title)),
      fileSizeMb(size), downloadsCount(0), isRestrictedAccess(false) {}

bool DigitalArchive::checkAccess(bool authorized) const {
    return !isRestrictedAccess || authorized;
}

// ---- LibraryConfiguration ----
LibraryConfiguration::LibraryConfiguration(std::string key, std::string val, std::string cat)
    : configKey(std::move(key)), configValue(std::move(val)),
      requiresRestart(false), category(std::move(cat)) {}

bool LibraryConfiguration::isRestartNeeded() const {
    return requiresRestart;
}

// ---- SystemLog ----
SystemLog::SystemLog(std::string id, std::string level, std::string msg, int code)
    : logId(std::move(id)), severityLevel(std::move(level)),
      message(std::move(msg)), errorCode(code), isArchived(false) {}

bool SystemLog::isCritical() const {
    return severityLevel == "CRITICAL" || severityLevel == "FATAL" || errorCode >= 500;
}

// ---- LibraryManager ----
LibraryManager::LibraryManager(std::string name, std::string branch)
    : libraryName(std::move(name)), mainBranchCode(std::move(branch)),
      totalBooksManaged(0), treasuryBalance(0.0), systemMaintenanceMode(false) {}
